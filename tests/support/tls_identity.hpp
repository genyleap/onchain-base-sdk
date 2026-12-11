#pragma once

#include <filesystem>
#include <memory>
#include <utility>

#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>

namespace onchain::test {

/** @brief Create an ephemeral loopback identity; only its public certificate is written. */
inline bool configureTlsIdentity(SSL* handle, const std::filesystem::path& publicCertificate)
{
    // Ephemeral, public-test-only identity. The private key never leaves memory.
    std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(
        EVP_PKEY_Q_keygen(nullptr, nullptr, "RSA", 2048), EVP_PKEY_free);
    std::unique_ptr<X509, decltype(&X509_free)> certificate(X509_new(), X509_free);
    if (!key || !certificate) {
        return false;
    }
    auto* cert = certificate.get();
    auto* name = X509_get_subject_name(cert);
    const unsigned char commonName[] = "localhost";
    if (X509_set_version(cert, 2) != 1 || ASN1_INTEGER_set(X509_get_serialNumber(cert), 1) != 1 ||
        !X509_gmtime_adj(X509_getm_notBefore(cert), -60) ||
        !X509_gmtime_adj(X509_getm_notAfter(cert), 3600) ||
        X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, commonName, -1, -1, 0) != 1 ||
        X509_set_issuer_name(cert, name) != 1 || X509_set_pubkey(cert, key.get()) != 1) {
        return false;
    }
    char san[] = "DNS:localhost";
    char constraints[] = "critical,CA:TRUE";
    for (const auto& extension :
         {std::pair{NID_subject_alt_name, san}, std::pair{NID_basic_constraints, constraints}}) {
        std::unique_ptr<X509_EXTENSION, decltype(&X509_EXTENSION_free)> ext(
            X509V3_EXT_conf_nid(nullptr, nullptr, extension.first, extension.second),
            X509_EXTENSION_free);
        if (!ext || X509_add_ext(cert, ext.get(), -1) != 1) {
            return false;
        }
    }
    if (X509_sign(cert, key.get(), EVP_sha256()) <= 0 || SSL_use_certificate(handle, cert) != 1 ||
        SSL_use_PrivateKey(handle, key.get()) != 1) {
        return false;
    }
    std::unique_ptr<BIO, decltype(&BIO_free)> file(
        BIO_new_file(publicCertificate.string().c_str(), "w"), BIO_free);
    if (!file || PEM_write_bio_X509(file.get(), cert) != 1) {
        return false;
    }
    file.reset();
    return true;
}

}
