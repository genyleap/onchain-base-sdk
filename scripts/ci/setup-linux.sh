#!/usr/bin/env bash
set -euo pipefail

# This provisions an ephemeral Ubuntu 24.04 GitHub-hosted runner, not the development server.
test "${GITHUB_ACTIONS:-}" = true
test "${RUNNER_ENVIRONMENT:-}" = github-hosted
key="$RUNNER_TEMP/llvm-archive.asc"
curl --fail --silent --show-error --location https://apt.llvm.org/llvm-snapshot.gpg.key -o "$key"
fingerprint=$(gpg --batch --with-colons --show-keys "$key" | awk -F: '$1=="fpr" {print $10; exit}')
test "$fingerprint" = 6084F3CF814B57C1CF12EFD515CF4D18AF4F7421
sudo install -m 0644 "$key" /usr/share/keyrings/onchain-llvm.asc
echo 'deb [signed-by=/usr/share/keyrings/onchain-llvm.asc] https://apt.llvm.org/noble/ llvm-toolchain-noble-23 main' | sudo tee /etc/apt/sources.list.d/onchain-llvm.list
sudo apt-get update
sudo apt-get install -y clang-23 clang-tools-23 libclang-rt-23-dev gcc-14 g++-14 ninja-build python3-venv
python3 -m venv "$RUNNER_TEMP/onchain-ci"
"$RUNNER_TEMP/onchain-ci/bin/python" -m pip install --disable-pip-version-check cmake==4.5.1
echo "$RUNNER_TEMP/onchain-ci/bin" >> "$GITHUB_PATH"
echo "CC=/usr/bin/clang-23" >> "$GITHUB_ENV"
echo "CXX=/usr/bin/clang++-23" >> "$GITHUB_ENV"
