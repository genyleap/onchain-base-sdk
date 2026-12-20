#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

import onchain.core;
import onchain.crypto.keccak;
import onchain.base.bridge;
import onchain.evm.events;

namespace {

namespace core = onchain::core;
namespace bridge = onchain::base::bridge;

core::Address address(std::uint8_t value)
{
    core::Address::Bytes bytes{};
    bytes.fill(value);
    return core::Address{bytes};
}

// Captured, read-only EIP-1186 witness at Base block 70635884.
// State root and block hash matched between two public providers.
// The code digest and output tuple digest were checked with Foundry.
// The portal identity below is a fixture: this is not L1 game qualification.
int observedProof(const onchain::crypto::EthashKeccak& provider)
{
    constexpr std::array<std::string_view, 9> accountHex{
        "f90211a002cc1a6d8c1e3c257bdc0e45a60e7c4f316ac438e43184a2fdc09af77f39047aa00f60fc07a2bd45d562d62d"
        "cacdb75fad88fb4fd4ad00bf69c3ad3c1941309049a05556a6a8bd8c81ab124e48be6b551f1ffaf17a71418d60bbdf37"
        "67767559f425a04fbb4181b38709615a5a2afa5a435e2766b0b766d355e99710f92fdef6e40881a055bfe2c192a8de6f"
        "5577ddfd5d40bb7b62bed44b29369045d3fca53e3d9f82cea039ccfd3bd7e444aa3380b6f0a672c7a790107f617ac804"
        "82e504d8b0ead45aaaa0aaa46e0cec8efec16de94e3bce6bd9d9d317541140e7f89705ae8ad60a48ed66a014c7ce4ff1"
        "3979bd35d519ecf09b714530ee3e43c43023214a19491c4f0438dda0d5ef45029ca3a71318a06a8db8da85370c5aaf2d"
        "9efed081ae8b336cae5511d6a029a8d0b8d4df6cca25e32dbef508f9b724d015a6d3fc971f022ca924b2627834a07e7c"
        "f3d74a443807127539ae6881f3b868dbf037e0ffc114c35150462ab8e09fa0b0aeb1ab552d52933203e22b8ee9964d65"
        "4e70181f449368716a9fe9140045d2a0749de99489b661deed13f993d26ca7a11d64b9b65ca06fdd2392e2d47db20942"
        "a048b7c5cb9563209a30337b975b1bfbd9950431c63c40eeb16027fccdcde83dcea0db5e382836caffe6146383435f72"
        "848181cef8b791c9f63d798a8723543f3a1da0f5e5b658d05259c582b55b5a8d6a3e1fc3226531c187e4e75b8a4809f4"
        "352de680",
        "f90211a0adc26db6defa4dbd73c8d81fc2ee50e22cb847f82b77242b5168af2b325afeb4a0f6fea4a5e56568d2ff2259"
        "5c150a3b116a204ebcdf27c78f5185f55e16a56649a04b7700f6958e2df89f6f76ea5714fd92c18b296a666968b5cb37"
        "3d54ef71c0b2a0e498ef89a164fb52d83310c9692fc9436ad2c1220aa385d7a9eee086e2d76416a0a1866975f9adfc97"
        "1452a1585e549881f741916c5e62bd139560030e773f8bada03089c54d7766465bea6ee40831fce9f584a9db691adb8f"
        "32538dee374a91aaeda00f00cd661f429dde1c719a8c9259c414f7a076bf9e0a48569b7b4e824732d24da0f4108e2f5e"
        "f785f249657137078355596808cece34f1ef2ae077e61deebde4dfa0a21133fe6fa9406c6c11a8caf3fbf021deb32b34"
        "819a8b3bb0a175615ce219a3a0238bee9988ccb98ccccd153eea2beabbe5c687d22bb6a98074137ecb8f35c8c3a0dcf9"
        "2287f8e888b4adebd38750bf4859a7f9debf27b7fa10ff5ab7a37bbbfe0ea0006cfd5612c810707ab5f14dfc3e62a855"
        "2ccc677ae2f7dd017e45f365343ae0a084e2e47603c5ec22b73e5d122daa304dbed7121c6bde3772654c44cf2f145139"
        "a0ffd0e85af0ccedf0a316b2dad168c78d234898b709f459a09e9db2043573df0fa0033137f247aefc3fbc89830029ba"
        "8ca33fc552d6af65f8d0eed5bc705f25ff61a0261285c505f5a3debebb538ae80609ead0faa74f3390e38749d71d8646"
        "93360c80",
        "f90211a0c07b43c8dcb9c2a81699c14ad1e49d955ba4cc4cbfddda5a231b395fdd8a18bba01e29e1c2a4598291fee4fe"
        "f6e3c84512f4703fb9307a31f47daab2f73c60bbf3a0b08880b0b585caba57709de0df7c62c04299b49018aae22a7c10"
        "3cc52991f923a05401d62f4fb9a6f3aafc37a6d82323625518712b48b41ca3fed34bffa9f77848a01913b8ec37625480"
        "0e238c3c23d248eba1e6ccda3fd95a66c69b9e60c4cf1a6aa033d0f9e3e4b904b6529251855917e4e68c145981647863"
        "135e50ad6ab54f7c6aa0ef90b42eb98ff54ddd545e3deae04a0d40f13e065fb74f3272329c2c85c7ec67a0a2c719b24c"
        "6b45079145e6575a8d264a0d7ed9c0cfb6ccc9330a94fb52a684b8a0fcb4dde42f1306016c25f4c45fad438c9c7f5cd3"
        "37f256f129ca6d3212b78483a01279e2fec4deeb64bc403b1a1ebe282b9e802450a81060380e7c0a9107cf899ea00952"
        "a6f6196cf8f9769174e732261ab2b8dc7c04a875a94f39dedc2be1e90fa9a0f005ef62c5015763aa620d755a65b04639"
        "6a0db34d5c850cf10e058ebca493f5a0d4132f4426aff87eb5292f1040147873d5ad8c7ba094181f8f0e44f27bf06ed8"
        "a029fd971be80c9789da4c602b3527f2fe158bf344d23130de1839f3f68efae53aa09f77d4582c0749668730bd004110"
        "0b82d7978db333dc54ffaa63efc2f4b961caa0c8611d9b4f5f1de12a7c2f1cc7228738a8e1ac214319445ec090b7ebdb"
        "4a24e680",
        "f90211a05d931dbe046764c44e0a9f952b8158ee5772f45ab190a2d088508f5e66de3069a0394cd5b04c745083d7513b"
        "c8e6420d90014a319e2866f58101a48962d43b01a3a0c53ffe17790771191e654afb707101d0e816f71169d88a515940"
        "a04b5ab111afa071e7759716eb541c23da6031767c43d3d4f157d836756abadacb2b7bd02cbf0da0888f44c8c74c11a1"
        "b64a986f6543e8e01df38ad35a564c0dfb65524273a0313ca0948d4633e0e5f7bb2d29cc59da64834908bf404ed51ec3"
        "8f0a0ea33c4d6d910aa02e5f09d219f6c5c3154ebce7b41119bded840d7fbb409e2c3f5eaf67d8195ea4a00d93edc23e"
        "7c4a75f9fb117f765989deaac14999948c62b78e55fd7a64015a4aa0102fa2b653c530eb9c6ffaae3dc65aaddf5ad8c7"
        "cced50671dcc54bdcc14ad92a0f2ad85c4661d5889790304fb71f71331a4d628072b78cd24dd4e2fe1ecf3fcdfa04f8b"
        "5d65d44aa89dcb14b02b44f2ab6a8e5d20bbad04995be9deb7f8f81e017ca0de42f3b8175357e8f0afa9d1a7f0cf1ae8"
        "2445b423871ffd0ae540ec9a351a29a0687b5f34cbd078487101902a8769bc5f44a0d041ebe8ffc8830c2c4022eed565"
        "a09175f0e80f92bb372e9d11aa3ff616c4692559bb788570d38a7ec191b914558aa0e209ee117794c2ce856cf875256f"
        "6c890b7d769232c1b370f43295039a0b7db1a0140e4f0156205f6481fe72decb58cfcff083443f73bef4552adbe80985"
        "12802280",
        "f90211a0f6ecc020d0f5a577dc95ee89d1c4d74b487e411c224a4fe7d4dd2bb0c3b78083a0edeceab71a5dca78a1cd81"
        "7eb75fd6dfc55bf964ce7dea1d19d8e2775febc8eda0a2c5e50d7e78e1bff8e60dd62b2e6d191ee7fda4dc6b9c66ffbb"
        "d63b44fe07d0a0a7a975d8218c3177eb9ecf11bd6ca9f479bbfb1f86e438d06d9cb83098c9719ba0002d91c1e955a12f"
        "7633a300fb62739619619e0e1f32b9d8ee3836de3cf05b8ba0eac9a8f7e0034514f5d908890187906af8fa83aed4182e"
        "7830af6ba82f71f346a096944859d0d4c75abe402f5a582cb10ef8cd1b51b5f3e87cef1f124124b7b854a01b064ebaf2"
        "dc0641a47a120f491aca4fd516c3755cde7e1fb6068e7edffc7170a01679a5bfe7aa6ece1e7d71a4301722a34d7f28e9"
        "8bbcd424a6d8f4a5932ba64fa07e3ce4b7dcf438ad0475b41eebfb7646adff4d32a8b683b96ce5ead734072b8ba02357"
        "89fbf99a7abc78d654896112afc52cd83002c34b6dd8a268cb82711d1327a078333071ffe382924990e0db572c46dbe3"
        "ffb6a4044a9799be05043eb8f752daa04381ae740978212bf01241ae630d232954eab6eacbc06c70c3d4714e6434a9f2"
        "a0f8d3c52595ae5136279e082624711be3ad4ea10d7d2f15f4f7bd70771c3b9063a06ca18176a773325daed439fbc95d"
        "f77f12b0e658379da671c22607eaa113d25aa041353de4b8375e18410ae554a8fb009dd22e2124009bfe3974f2a3426e"
        "cf068f80",
        "f90211a0bfd019568c429c37cdf7585f29cb19509bf30ce655c6711753cacbf8383bea06a0985b22a184124f827f6196"
        "e0d3ef8fbabbc7ed113bda7efe2aa6b29de0197cdfa0973b8376d770d9c6755965d515685977c2e0194896bf4038f94b"
        "186737bcf0efa0619c6368691298bbef8788f91d7bd7ebee379711af88909e51334f27e667acdaa0b475d699a2559a5f"
        "76f2ddc4b3f106fd98ec7fa1ce62b65314a78bd1e743d0dda0e2b17d0086493bee8018c59898a4cff1ab6591cb48a863"
        "64852eefe44fb2ef37a09aeb79b10f0a99bb39c9cab28b09ee39bb92935eeb92f4df6d01b3f40045d35aa05a7b95eaae"
        "12aa9f14fda75ed598edb0541f9aa374511913c469a787ba1f0f22a01dcc9f923ccc31706a4732da5f09eb540a467d45"
        "c22be727aa326696f7d27b69a0c80291932c26cb6d5540373bb518589f13b6d846440787c818421d1c8db034b4a0c057"
        "096fbca7d387ee16b8655082cc2773e37a6ca2d3fa0c974a4450e43dd2c6a014032be1c15b5396d56770f2883e6deae8"
        "4ddd7fadd6d76aae204cb51277ab8aa0ab5ed7c433cb2fb4d4c48957b4a37920c290200431035902aa67f8d1a3dd5555"
        "a05f6b877f29479a2fc6e76eb58d4ae6fcf59b31023c8bb13087568b3936802590a017ab1270e220ab6f79f0f49d2ee1"
        "df9569af8d7959eef96c4b9351dacfbbab31a0436e455a548b0753c187d3fa2338805dcd3b34340c6db673e83038922c"
        "0a850680",
        "f901f1a0f00fc38d44029e54136049364912124fbfdb9add09c762fdd46829baeb818468a0d44d260f70639a5a8f56fe"
        "9697959a28948ff6112d64f122fe404074d6a6b62fa0ea476966a005ad837f4500ffd01c32e29fcaba1cf4375b5073c8"
        "177e5d0cbaf4a02ab5480ff26e3a031207ce00c8f7c3f630399b4c8fc5fd4f8f262d106f9746baa0c0b9241555e8e0ed"
        "f0d6c623b8e49be9f05e7c53124ea322bc3f1b06a57421a2a01efc9f1d4bdb0e4ee007b05e9aab4be73fec4aee6b0cee"
        "e8ad7f196bd7ce254ba04f54c550d07d45e5685d0e89771397c2bca16e4a7f6042aadab80ffed8e94fa8a04353af6b49"
        "4c61a922f3e4008490e79ec7a42bdc7b3f213f37c7dc6f802c0143a0d97c6a3bf7bb1fa07d01a404265a7c51255f112b"
        "23a7fbd4b3be71eff181617ba065b0459c47b7668395147f76e55cbf4ecf17f70434a08c12c2aa641b0c37ffc2a0cb65"
        "94b596bc129e08ee4888c5e10151380abbedb44cfde602b96742d3eae3d7a02048a2df24ef6eec08d7198623257ec407"
        "8d23e90539e47d66ac51742a3b0cbfa0e38a25ce07a9802b7d39e06e426b297c06938018a4bce4b1707e7c4d42dafb3b"
        "a0568d8b8dbe431073e4140d5f6516b94caaead73912ee7ba304b79324014fe8bc80a0cf7567d7d475eb60c3e1abb315"
        "d027b78afd9b5020cf77f382148127de157b6380",
        "f851a0138f928f193eb45a58e1d5c9acabf5f00a991bcee7a57b7fa55cd09b2c240ab980808080a0c5e9eb9d85750cf9"
        "687a40f8441599e389c6e4265e16ab09413100116e40e4bb8080808080808080808080",
        "f8709d20147f4cc0e0156d993334777d699c312c2fe454f8b3fa338ed309f4a0b850f84e3e8a4e20c6c09958b5f8526c"
        "a046fe1218fd6012f1af4d3deb8ebbfe431ac1a08f7a1dbf74c8a0f514f5226d50a01f958654ab06a152993e7a0ae7b6"
        "dbb0d4b19265cc9337b8789fe1353bd9dc35"};
    constexpr std::array<std::string_view, 6> storageHex{
        "f90211a041b2a83e0012b9c6722871ee382b97cb566734e0884e157a5a504ffde588d3a8a01a88dddadac1bdc3e3b26d"
        "6cb1dab9d150c78f8a7e8360981ccb1300d471d3b7a0dd925ad01fed0d11a67bf0ef1431ec63a1a6f1af5b741d66b593"
        "2909d403b5e8a0848f89c39bec351cbbfd7f0436e92c2372e99c0f9722db6fa4524447d7a39d20a042fce72c175f6e30"
        "399490c886c49ac8dba68eb458b4702e46fefa641755f486a02d7d4d52f915d6b3ffa4906bd0450d47b333e2a6626959"
        "df3a71a7716fda89a7a030e3df8710abcd6ea219ca5c8e25c0dbb637a00e6a9632298cdd497a08890547a0fb95592f34"
        "396e6ecbf9b9fa810788694d5e91b93d7718eca429bdb49851542ca01c87f6d2c4db59818ea3860f28fb95705d451e65"
        "d07763d7d7cbefbb96cc7f18a033554b3ec1e9604aaf2a25f1317fee5744442d4678a40a7d3268442ca7593d64a07a63"
        "e6a410c2d0d0cc772515062199090387561bf48093647df14eb912ef26f3a01f829856daf87d425e5f681191eee0852a"
        "341bc41444e9085c0c42678f43e015a08a9c352696d62c93fa34ca37c760d500437a270cfef1055568a192656d66391b"
        "a01bd925276e28077bdefc4d7133eac3b3304bab319b454aaa504a48972dda3ef2a0a07149ddb786fcb46f373484c6e5"
        "f2415adf6c4078cf548b405cbeb200541ed3a0a09df347b047f43dd72318fdddbc7780754504296c7827cca5c6d5c2d1"
        "c5c61880",
        "f90211a0d233f6f6ac2bae27770c1d9f74f62999140f1b200bb94c7bece2c21fbef34efda085f829e9a04a0867df4821"
        "6cc0749c567c3cf6abe6fefb8ab414e06cbcd7e601a0c0fea8724d6c7ed84b8472b41682012060199b5167debc12a0fc"
        "232d3fe3f993a08a47e3a2b928ad444d7551b0e44518c6a6b3113dc0277ed2ba2f29dccac2a990a06d3733d0e4bdf7b6"
        "cf7204fb6d1f2d609d11c0be472f8261fc02b2f644874968a0ac73967756c043b4dc439500bdf64b63a3913e82984702"
        "2ca73e2a666637d78ca0b9f8d3106fddb1b0196d6848a04136da9a883339fdaaf687db12f82f705374f0a05080667d55"
        "aa441092129ce9cca6d47963c49bda7088600beca78b8698979282a08d77949e35e62a2dac6d2302edecdb2011faa165"
        "56632e1426231eb09977eba3a00145057fdf903a2afdd8b8af4bad0e035af3c1be9dec8a42bcade1dfa033cf10a0c46b"
        "df6533924eefa310a9a907eb6e86a827597f80c6570abfcd524e6766d46da051900842a619224b41d059a819799f3c78"
        "6c381f42c1fc2b9e77285ddc8d4620a04b024f6728425759f33d617141f51ca9dff3e824d217ba4f9c05c51f7f899e37"
        "a0ca6c82987693bdb78aead888541beee8a8edf62be8a4427627ac667cf13b425ba0d4fc83fd5c2adef2a411c6229072"
        "8952417b9c8496f803131de476e4a7788297a0f6ba12efc743b9caaddd26d6e1853b25db928733cbf1a3d6850f84745a"
        "0f7d5080",
        "f90211a0f0bc4386f19dedc064585c7ff7489253e69e5751695285eecb26fb6c889529e4a0f5d89ca260ab4cec320b29"
        "616321ab87e0d0c1be84af490f59c084cf39f02ea4a08520ba00008bf13e3bc0f4f608cf1dde67ba0003bf0b99d5b45a"
        "fa890ede522aa0a50854e3d0b7e75bb7b95e4addac9933841b98e7f099d7a0bd4834b34cbeed04a05d408b5533c8740b"
        "71975a95ccae4fb38d5fa97beae585f6a80b7003a6027cfda089d8b991315d2e7b95ce4ef15df10f77883b947d673caf"
        "caad2d8267d40c1848a0364b78299ab9e3c161b2836bd775e090c7c10bf12db91f60427c5ba604c4355fa0d97c5fb2f0"
        "4bddd324d5cda4c66a946b7a2e230a7d01f9f875f40f05425a4f95a0b4e249f0daecb8b9370d586616ebf176a6dc90ca"
        "4c7e33c9de27b427faa81b12a0da67590aed1aa9a290031374af0d83965d267a0d0d4bf7fcb2a66cbc681f067ea01ffc"
        "205fea3b230c48bb9c6828a875c7f5f4d523bbfbc55f55a9b8babf4b3841a02ac8ab5377420ca43b097ea166119c3a86"
        "63a06d8425882ea2674d5a4c7535e1a0ebcee54ca70f992c1ccade64178b784fa3e224b68e5f3c5125260706d7e224c8"
        "a03be8bbf3415fd268a4d5874a6d52c9c87221c9edb04f7c3aa62ea42214a2559da099d709664e5e4b4f6649f93e41ee"
        "2c278d8bb596fdb3adf36c1ada219c5ec855a017f9875f1448fc3190753521b7754fe139aea060c990c4b7c1c1716c53"
        "3357af80",
        "f901d1a01307c7008a700b0dcddc323e8f32fc900ac7d0c333fbd5fd5ec966a5d10540eaa001716b42caec3a9f19672d"
        "2d813b34a725aa40d14c0a29b9bcbc63cfd25fe30ba0eec9fb6f8de9ec83ef544d55d5eea506f7bfb5fb27fa67073228"
        "8261e7189179a0b7c1288b551ae32aa8fca9ee48a8ce2a81d4f8262d38bc7cf0ec289620767c35a0227855feb9f3ad25"
        "3817d6b2954cede0fc96f8bd3c0dedc91aa1ecbd8849f175a0e5c13f8942128e334717af96e763baf269f28d638f81ee"
        "8ed28760db14943353a06804bae9af91bc4f5e54f1d9c38d939aa510d4d946785c97492c7cb2d35a9973a07985ba0ce9"
        "1acc65bd0c8093558b6f786917ae984079ebad82894df9bea2c92aa05619829a08661cccbdfb54d65ca509e8179d65d0"
        "636d3cfc833f2fc06794d18280a09617a0ed74c1431f0dfbbf1623a6297a3d2c855c0d479f15510c21a2e9941f64a02c"
        "feacd5b1d37b4748d6216029a9dd05bcde068b66c49186653dd1411e14d25f80a0a603845781766854bbcbed9c089c6e"
        "a12fe4257f7f4225eeb5d9506ed4c87fdba0b9523e5bd8ee4ef3cb666da8efca9c488fc53d5662ac9aa24a4f06241210"
        "3e42a0f7ff0cfff3283c0ddddd39b507ac55cdb24dd0d024e15a2460b9ed5994e2f08780",
        "f851808080808080808080a043067a5fd71246924795b92833881e14792b863ab01d2c555d688d64306008bba084bff1"
        "a0dcb8ba62ecf4f358312d5d6fa9ddeea2383ae3d57143accec5618c25808080808080",
        "e09e36a8c500b10b04db64eac6fff506bfe5a71901ebc38037c4c954ca7fcdd601"};
    const auto decode = [](auto const& nodes) {
        std::vector<std::vector<std::uint8_t>> result;
        for (const auto node : nodes) {
            std::vector<std::uint8_t> bytes;
            bytes.reserve(node.size() / 2);
            for (std::size_t i{}; i < node.size(); i += 2) {
                unsigned int value{};
                const auto parsed = std::from_chars(node.data() + i, node.data() + i + 2, value, 16);
                if (parsed.ec != std::errc{} || parsed.ptr != node.data() + i + 2) {
                    throw std::invalid_argument{"Invalid witness fixture"};
                }
                bytes.push_back(static_cast<std::uint8_t>(value));
            }
            result.push_back(std::move(bytes));
        }
        return result;
    };
    const auto accountProof = decode(accountHex);
    auto storageProof = decode(storageHex);
    const auto hash = [](std::string_view text) {
        return core::Hash256::fromHex(text).value();
    };
    const bridge::PortalRoute route{
        {core::UInt256::fromDecimal("8453").value(), core::Address::fromHex("0x4200000000000000000000000000000000000016").value()},
        {core::UInt256::fromDecimal("1").value(), address(5)}};
    const bridge::OutputRootProof root{core::Hash256{core::Hash256::Bytes{}},
        hash("0x16a511f6c02433e74a0dd2e2f862e1000d939f7a6bcaa6d0d9ca2d72da7812c9"),
        hash("0x46fe1218fd6012f1af4d3deb8ebbfe431ac1a08f7a1dbf74c8a0f514f5226d50"),
        hash("0x57b48d62be8c23ad1b5859a52137cc1f19f6c55e9afd30b0c1703d0752cd2b47")};
    const auto commitment = hash("0x61a7edd14402257f45cfa743d4840946a33c62eb62056eaa22cfd87e7e88799a");
    const auto codeHash = hash("0x1f958654ab06a152993e7a0ae7b6dbb0d4b19265cc9337b8789fe1353bd9dc35");
    const auto withdrawal = hash("0x8de7d1d4f977cc6809f5eb134e1ad77f89dcf8361cad8cfbc803e60ffb6de3c1");
    if (!bridge::verifySentMessageV0(route, withdrawal, root, commitment, codeHash, accountProof, storageProof, provider)) {
        return 14;
    }
    storageProof.back().back() ^= 1U;
    if (bridge::verifySentMessageV0(route, withdrawal, root, commitment, codeHash, accountProof, storageProof, provider)) {
        return 15;
    }
    // Reconcile the same historical source receipt with observed L2/L1 flags.
    // Read-only flag compatibility is not an assertion of Portal 6.0.1 ABI
    // equivalence to the pinned v1.8 proof/finalization profile.
    const bridge::PortalRoute deployedRoute{
        route.passer, {core::UInt256::fromDecimal("1").value(), core::Address::fromHex("0x49048044D57e1C92A77f79988d21Fa8fAF74E97e").value()}};
    const std::array eventTopics{hash("0x02a52367d10742d8032712c1bb8e0144ff1ec5ffda1ed7d70bb05a2744955054"),
        hash("0x0001000000000000000000000000000000000000000000000000000000020e7e"),
        hash("0x0000000000000000000000004200000000000000000000000000000000000007"),
        hash("0x000000000000000000000000866e82a600a1414e583f7f13623f1ac5d58b0afa")};
    constexpr std::array<std::string_view, 3> wire{"000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
                                                   "000000000000000000000000000a38b30000000000000000000000000000000000000000000000000000000000000080"
                                                   "8de7d1d4f977cc6809f5eb134e1ad77f89dcf8361cad8cfbc803e60ffb6de3c100000000000000000000000000000000"
                                                   "00000000000000000000000000000204d764ad0b00010000000000000000000000000000000000000000000000000000"
                                                   "0000f9760000000000000000000000004200000000000000000000000000000000000010000000000000000000000000"
                                                   "3154cf16ccdb4c6d922629664174b904d80f2c3500000000000000000000000000000000000000000000000000000000"
                                                   "000000000000000000000000000000000000000000000000000000000000000000055730000000000000000000000000"
                                                   "00000000000000000000000000000000000000c000000000000000000000000000000000000000000000000000000000"
                                                   "000001040166a07a00000000000000000000000021bfbda47a0b4b5b1248c767ee49f7caa9b236970000000000000000"
                                                   "0000000027e3bc3a66e24cad043ac3d93a12a8070e3897ba000000000000000000000000ca2c728727ecd1b7676003f8"
                                                   "2545aebd731d13fd000000000000000000000000ca2c728727ecd1b7676003f82545aebd731d13fd0000000000000000"
                                                   "0000000000000000000000000000001fe190af3430cd135e000000000000000000000000000000000000000000000000"
                                                   "00000000000000c0000000000000000000000000000000000000000000000000000000000000000e7375706572627269"
                                                   "646765313034000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
                                                   "0000000000000000000000000000000000000000000000000000000000000000",
        "0000000000000000000000000000000000000000000000000000000000000001", "0000000000000000000000000000000000000000000000000000000000000000"};
    const auto decodedWire = decode(wire);
    const onchain::evm::events::LogPosition eventPosition{
        {deployedRoute.passer.chainId, 70205880, hash("0xcb946c567d65719002f0cdd3d65e4fb9c6dd497f72ea97e01fcd7a6ca71f1330")},
        hash("0x51faad8271a96e9dbd4ae227fa580628dedce92fd12ed7d844784b393613ae8d"), 15};
    const auto event = bridge::decodeMessagePassed(deployedRoute, eventPosition, deployedRoute.passer.address,
        false, eventTopics, decodedWire[0], provider);
    const auto sent = bridge::decodeFlag(decodedWire[1]);
    const auto finalized = bridge::decodeFlag(decodedWire[2]);
    if (!event || event->hash != withdrawal || !sent || !*sent || !finalized || *finalized) {
        return 16;
    }
    const bridge::FlagObservation source{deployedRoute.passer,
        {deployedRoute.passer.chainId, 70635884, hash("0x57b48d62be8c23ad1b5859a52137cc1f19f6c55e9afd30b0c1703d0752cd2b47")}, withdrawal, *sent};
    const bridge::FlagObservation destination{deployedRoute.portal,
        {deployedRoute.portal.chainId, 26634063, hash("0xa9356d72a61f60275bee667ebb55c7e70e823494be49e303773b8eb0fb8d238c")}, withdrawal, *finalized};
    if (bridge::reconcileWithdrawal(deployedRoute, *event, source, destination, address(0), {}, provider) != bridge::WithdrawalStatus::Sent) {
        return 17;
    }
    return 0;
}

}

int main()
{
    constexpr std::array<std::uint8_t, 3> data{0x12, 0x00, 0xab};
    const bridge::Withdrawal fields{core::UInt256::fromDecimal("7").value(), address(2), address(3),
        core::UInt256::fromDecimal("9").value(), core::UInt256::fromDecimal("100000").value(), data};
    const onchain::crypto::EthashKeccak provider;
    const auto actual = bridge::hashWithdrawal(fields, provider);
    const auto expected =
        core::Hash256::fromHex("0x8a89ba2d43106a3597172270f4eb3f3b299ac97d33c73cfe50f753f4974f4332");
    if (!actual || !expected || *actual != *expected) {
        return 1;
    }
    auto changed = fields;
    changed.nonce = core::UInt256::fromDecimal("8").value();
    const auto different = bridge::hashWithdrawal(changed, provider);
    if (!different || *different == *actual) {
        return 2;
    }
    const auto marker = [](std::uint8_t value) {
        core::Hash256::Bytes bytes{};
        bytes.fill(value);
        return core::Hash256{bytes};
    };
    const bridge::OutputRootProof root{marker(0), marker(1), marker(2), marker(3)};
    const auto output = bridge::hashOutputRootV0(root, provider);
    const auto expectedRoot =
        core::Hash256::fromHex("0xfa846ba062c4f02c422636c114d4c22c219e0d7f9db2db9621eb6f655ac8a51f");
    if (!output || !expectedRoot || *output != *expectedRoot) {
        return 3;
    }

    // Synthetic canonical single-leaf state and storage tries. Independent
    // fixed RLP layout; the existing real Ethereum Keccak provider hashes it.
    const auto hash = [&provider](std::span<const std::uint8_t> bytes) {
        return provider.digest(std::as_bytes(bytes)).value();
    };
    const bridge::PortalRoute route{{core::UInt256::fromDecimal("8453").value(), address(4)}, {core::UInt256::fromDecimal("1").value(), address(5)}};
    std::array<std::uint8_t, 64> mapping{};
    std::ranges::copy(actual->bytes(), mapping.begin());
    const auto storageKey = hash(hash(mapping).bytes());
    std::vector<std::uint8_t> storageLeaf{0xe3, 0xa1, 0x20};
    const auto storageKeyBytes = storageKey.bytes();
    storageLeaf.insert(storageLeaf.end(), storageKeyBytes.begin(), storageKeyBytes.end());
    storageLeaf.push_back(0x01);
    const auto codeHash = marker(6);
    const auto accountLeafFor = [&](const core::Hash256& storageRoot) {
        std::vector<std::uint8_t> leaf{0xf8, 0x6a, 0xa1, 0x20};
        const auto accountKey = hash(route.passer.address.bytes()).bytes();
        leaf.insert(leaf.end(), accountKey.begin(), accountKey.end());
        const std::array<std::uint8_t, 7> header{0xb8, 0x46, 0xf8, 0x44, 0x80, 0x80, 0xa0};
        leaf.insert(leaf.end(), header.begin(), header.end());
        const auto storageBytes = storageRoot.bytes();
        leaf.insert(leaf.end(), storageBytes.begin(), storageBytes.end());
        leaf.push_back(0xa0);
        const auto codeBytes = codeHash.bytes();
        leaf.insert(leaf.end(), codeBytes.begin(), codeBytes.end());
        return leaf;
    };
    const auto storageRoot = hash(storageLeaf);
    const auto accountLeaf = accountLeafFor(storageRoot);
    const bridge::OutputRootProof proofRoot{marker(0), hash(accountLeaf), storageRoot, marker(7)};
    const auto commitment = bridge::hashOutputRootV0(proofRoot, provider).value();
    const std::array accountProof{accountLeaf};
    const std::array storageProof{storageLeaf};
    if (!bridge::verifySentMessageV0(route, *actual, proofRoot, commitment, codeHash, accountProof, storageProof, provider)) {
        return 4;
    }
    const auto verify = [&](const core::Hash256& withdrawal, const core::Hash256& expectedCode, std::span<const std::vector<std::uint8_t>> storage) {
        return bridge::verifySentMessageV0(route, withdrawal, proofRoot, commitment, expectedCode, accountProof, storage, provider);
    };
    auto corrupted = storageProof;
    corrupted.front().back() = 0x02;
    const std::array extra{storageLeaf, storageLeaf};
    if (verify(*different, codeHash, storageProof) || verify(*actual, marker(8), storageProof) || verify(*actual, codeHash, corrupted) ||
        verify(*actual, codeHash, extra) || verify(*actual, codeHash, {}) ||
        bridge::verifySentMessageV0(route, *actual, proofRoot, marker(9), codeHash, accountProof, storageProof, provider)) {
        return 5;
    }
    // Even an internally consistent trie must not accept a non-true value.
    const auto changedStorageRoot = hash(corrupted.front());
    const auto changedAccountLeaf = accountLeafFor(changedStorageRoot);
    const bridge::OutputRootProof changedRoot{
        marker(0), hash(changedAccountLeaf), changedStorageRoot, marker(7)};
    const auto changedCommitment = bridge::hashOutputRootV0(changedRoot, provider).value();
    const std::array changedAccountProof{changedAccountLeaf};
    if (bridge::verifySentMessageV0(route, *actual, changedRoot, changedCommitment, codeHash, changedAccountProof, corrupted, provider)) {
        return 6;
    }
    // A long extension with an embedded branch and two embedded leaves.
    // The selected path consumes the last two nibbles of the secure key.
    const auto selected = static_cast<std::size_t>(storageKeyBytes.back() >> 4U);
    const auto alternate = (selected + 1U) % 16U;
    const auto leafNibble = static_cast<std::uint8_t>(0x30U | (storageKeyBytes.back() & 0x0fU));
    const std::vector<std::uint8_t> inlineLeaf{0xc2, leafNibble, 0x01};
    std::vector<std::uint8_t> branch{0xd5};
    for (std::size_t index{}; index < 16; ++index) {
        if (index == selected || index == alternate) {
            branch.insert(branch.end(), inlineLeaf.begin(), inlineLeaf.end());
        } else {
            branch.push_back(0x80);
        }
    }
    branch.push_back(0x80);
    std::vector<std::uint8_t> extension{0xf7, 0xa0, 0x00};
    extension.insert(extension.end(), storageKeyBytes.begin(), storageKeyBytes.end() - 1);
    extension.insert(extension.end(), branch.begin(), branch.end());
    const auto embeddedRoot = hash(extension);
    const auto embeddedAccountLeaf = accountLeafFor(embeddedRoot);
    const bridge::OutputRootProof embeddedOutput{
        marker(0), hash(embeddedAccountLeaf), embeddedRoot, marker(7)};
    const auto embeddedCommitment = bridge::hashOutputRootV0(embeddedOutput, provider).value();
    const std::array embeddedAccountProof{embeddedAccountLeaf};
    const std::array inlineProof{extension};
    const std::array expandedProof{extension, branch, inlineLeaf};
    if (!bridge::verifySentMessageV0(route, *actual, embeddedOutput, embeddedCommitment, codeHash, embeddedAccountProof, inlineProof, provider) ||
        !bridge::verifySentMessageV0(route, *actual, embeddedOutput, embeddedCommitment, codeHash, embeddedAccountProof, expandedProof, provider)) {
        return 7;
    }

    // Hash-linked child after the first nibble; the leaf has an odd path.
    const auto firstNibble = static_cast<std::size_t>(storageKeyBytes.front() >> 4U);
    const auto otherNibble = (firstNibble + 1U) % 16U;
    const auto oddPrefix = static_cast<std::uint8_t>(0x30U | (storageKeyBytes.front() & 0x0fU));
    std::vector<std::uint8_t> linkedLeaf{0xe2, 0xa0, oddPrefix};
    linkedLeaf.insert(linkedLeaf.end(), storageKeyBytes.begin() + 1, storageKeyBytes.end());
    linkedLeaf.push_back(0x01);
    const auto linkedDigest = hash(linkedLeaf).bytes();
    std::vector<std::uint8_t> linkedBranch{0xf8, 0x51};
    for (std::size_t index{}; index < 16; ++index) {
        if (index == firstNibble || index == otherNibble) {
            linkedBranch.push_back(0xa0);
            linkedBranch.insert(linkedBranch.end(), linkedDigest.begin(), linkedDigest.end());
        } else {
            linkedBranch.push_back(0x80);
        }
    }
    linkedBranch.push_back(0x80);
    const auto linkedRoot = hash(linkedBranch);
    const auto linkedAccountLeaf = accountLeafFor(linkedRoot);
    const bridge::OutputRootProof linkedOutput{marker(0), hash(linkedAccountLeaf), linkedRoot, marker(7)};
    const auto linkedCommitment = bridge::hashOutputRootV0(linkedOutput, provider).value();
    const std::array linkedAccountProof{linkedAccountLeaf};
    const std::array linkedProof{linkedBranch, linkedLeaf};
    const std::array incompleteProof{linkedBranch};
    if (!bridge::verifySentMessageV0(route, *actual, linkedOutput, linkedCommitment, codeHash, linkedAccountProof, linkedProof, provider) ||
        bridge::verifySentMessageV0(route, *actual, linkedOutput, linkedCommitment, codeHash, linkedAccountProof, incompleteProof, provider)) {
        return 8;
    }

    // Reference topic independently derived by Foundry cast keccak.
    const auto topic =
        core::Hash256::fromHex("0x02a52367d10742d8032712c1bb8e0144ff1ec5ffda1ed7d70bb05a2744955054").value();
    const auto addressWord = [](const core::Address& value) {
        core::Hash256::Bytes bytes{};
        std::ranges::copy(value.bytes(), bytes.begin() + 12);
        return core::Hash256{bytes};
    };
    const std::array topics{
        topic, core::Hash256{fields.nonce.bytes()}, addressWord(fields.sender), addressWord(fields.target)};
    std::vector<std::uint8_t> eventData(192);
    eventData[31] = 9;
    eventData[61] = 1;
    eventData[62] = 0x86;
    eventData[63] = 0xa0;
    eventData[95] = 128;
    std::ranges::copy(actual->bytes(), eventData.begin() + 96);
    eventData[159] = 3;
    std::ranges::copy(data, eventData.begin() + 160);
    const onchain::evm::events::LogPosition position{{route.passer.chainId, 10, marker(10)}, marker(11), 0};
    const auto observed = bridge::decodeMessagePassed(route, position, route.passer.address, false, topics, eventData, provider);
    if (!observed || observed->hash != *actual || observed->position != position || observed->nonce != fields.nonce ||
        observed->sender != fields.sender || observed->target != fields.target || observed->value != fields.value ||
        observed->gasLimit != fields.gasLimit || !std::ranges::equal(observed->data, data)) {
        return 9;
    }
    auto badTopics = topics;
    badTopics[2] = marker(2); // Nonzero high address padding.
    auto badData = eventData;
    badData[96] ^= 1U;
    if (bridge::decodeMessagePassed(route, position, route.passer.address, true, topics, eventData, provider) ||
        bridge::decodeMessagePassed(route, position, address(9), false, topics, eventData, provider) ||
        bridge::decodeMessagePassed(route, position, route.passer.address, false, badTopics, eventData, provider) ||
        bridge::decodeMessagePassed(route, position, route.passer.address, false, topics, badData, provider)) {
        return 10;
    }
    const bridge::FlagObservation sent{route.passer, position.block, *actual, true};
    bridge::FlagObservation finalized{route.portal, {route.portal.chainId, 12, marker(12)}, *actual, false};
    const auto submitter = address(8);
    const bridge::ReadinessObservation ready{route.portal, finalized.block, *actual, submitter};
    if (bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, {}, provider) !=
            bridge::WithdrawalStatus::Sent ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, ready, provider) !=
            bridge::WithdrawalStatus::ReadyAtObservation) {
        return 11;
    }
    finalized.value = true;
    if (bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, {}, provider) !=
            bridge::WithdrawalStatus::FinalizedFlag ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, ready, provider)) {
        return 12;
    }
    finalized.value = false;
    auto wrongBlock = sent;
    wrongBlock.block.hash = marker(9);
    auto falseSent = sent;
    falseSent.value = false;
    auto wrongReadiness = ready;
    wrongReadiness.block.hash = marker(8);
    auto changedEvent = *observed;
    changedEvent.data.front() ^= 1U;
    if (bridge::reconcileWithdrawal(route, *observed, wrongBlock, finalized, submitter, {}, provider) ||
        bridge::reconcileWithdrawal(route, *observed, falseSent, finalized, submitter, {}, provider) ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, wrongReadiness, provider) ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, address(9), ready, provider) ||
        bridge::reconcileWithdrawal(route, changedEvent, sent, finalized, submitter, {}, provider)) {
        return 13;
    }
    return observedProof(provider);
}
