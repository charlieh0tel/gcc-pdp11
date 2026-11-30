#!/bin/bash
#
# Build the pdp11-aout toolchain and run hello on apout and a 2.11BSD guest.
#
# Usage: build.sh [STAGE...]
#
# With no arguments, runs every stage in ALL_STAGES not yet completed. Named
# stages always run. PDP11_ROOT sets the output directory; the default is this
# directory.
#
# Stages are defined in stages/*.sh and ports/*/stages.sh, which this sources.
#
# Stages that use real machines run only when named, in this order:
#   run_hardware abi_native abi_link abi_hardware
#   abi_guest torture
# Stage compat_test uses a real machine.
# Stages kilo, dash, oksh, and overlay_test need compat, and kilo_test, dash_test,
# oksh_test, and overlay_test use a real machine. Stage torture_simh runs the
# torture tests on SIMH instead. Stage dash_smoosh
# runs the smoosh shell tests with dash on SIMH. Stages that use a real machine
# need:
#   PDP11_USER        account
#   PDP11_PASSWORD    its password
#   PDP11_HOST        machine for native compiles and tests
#   PDP11_HOSTS       machines that run_hardware uses
# Optional:
#   PDP11_REMOTE_DIR  directory in the account's home (default tmp-YYYY-MM-DD)
#
# Requires: gcc, g++, make, curl, patch, xz, python3, and git. Stage simh builds
# the Open SIMH pdp11 into tools/simh, not on PATH.

set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly REPO
readonly ROOT="${PDP11_ROOT:-${REPO}}"
readonly TOOLS="${ROOT}/tools"
readonly TOOLS_PATH="${TOOLS}/bin:${PATH}"
readonly SRC="${ROOT}/src"
readonly BUILD="${ROOT}/build"
readonly DL="${ROOT}/dl"
readonly IMAGES="${ROOT}/images"
readonly SYSROOT="${ROOT}/sysroot"
readonly HARDWARE_HOST="${PDP11_HOST:-}"
readonly HARDWARE_HOSTS="${PDP11_HOSTS:-}"
REMOTE_DIR="${PDP11_REMOTE_DIR:-tmp-$(date +%F)}"
readonly REMOTE_DIR
readonly HELLO_DIR="${BUILD}/hello"
readonly HARNESS="${REPO}/test/harness"
readonly HARNESS_PATH="${REPO}/scripts:${HARNESS}"
JOBS="$(nproc)"
readonly JOBS

readonly TARGET="pdp11-aout"
readonly GNU_URL="https://ftpmirror.gnu.org/gnu"

readonly BINUTILS="binutils-2.47"
readonly BINUTILS_SHA256="154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff"
readonly GCC="gcc-16.2.0"
readonly GCC_SHA256="e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e"
readonly APOUT_COMMIT="e469976542b1e28c90a504c69bdf0bc0704764ef"
readonly APOUT_SHA256="489bc06dbb31163b5123033bebc0c071047194fddcbb37303d8e721a8961b6e3"
readonly CRT0_457_SHA256="adc38ddc43a2b923aa7bc95debb5d499f94b5353a2ef358df567baa4437276aa"
readonly LIBC_457_SHA256="cb09eb8a24c96dc43de6e5506cacb56635d6f59fc95cf5d24140e57d954705c6"
readonly LIBM_457_SHA256="7a074b2a8702adf0f4f055a614134ceae2c5881ddf5def2d130358141ecd7e4f"
readonly LD_457_SHA256="dcb80ac3fb3c685ee694127582ded989ccd1a7b47ec3c098786fb33504fe8f64"
# Patch level 457 sysroot: pdp11_stuff release, built from TUHS tape 457.
readonly SYSROOT_457_RELEASE="bsd-pl457-r5"
readonly SYSROOT_457_TAR="2.11BSD_patch457-r5-sysroot.tar.xz"
readonly SYSROOT_457_SHA256="d1b8e6309156937ecd6e128f2f7cc7ab1bf5a684214248068582de19de067791"
readonly RELEASE_457_URL="https://github.com/charlieh0tel/pdp11_stuff/releases/download/${SYSROOT_457_RELEASE}"
# Patch level 457 RA92 image and its SIMH config, from the same release.
readonly IMAGE_457_XZ="2.11BSD_patch457-r5-default.ra92.xz"
readonly IMAGE_457_SHA256="8e04e7bb43c3b70b20cbc27cde653ae797d24c827f2cad0285a076cfe6d9b4b3"
readonly TEST_INI="test.ini"
readonly TEST_INI_SHA256="7dce420c7b75ab2781cf0e0d8a9137cad2942daa793ac707e9b5ed8360b6dd70"
# Builds the Open SIMH pdp11 that built and tested the image, at the commit in
# SIMH_COMMIT_FILE. Both from the same release.
readonly BUILD_SIMH="build-simh.sh"
readonly BUILD_SIMH_SHA256="af1d67ef394d4b6bbcf86647c04f49998f62b2a6f8c07e30f498c6dafd1e8da6"
readonly SIMH_COMMIT_FILE="open-simh.commit"
readonly SIMH_COMMIT_SHA256="02df02815cab54865a50257483911535a8bc94f28ea3a733d1f870db40a11db4"
# scripts/guest.py runs the simulator named by PDP11_SIMH.
export PDP11_SIMH="${TOOLS}/simh/pdp11"
readonly IMAGE_457="disk.ra92"

readonly COMPAT_DRIVER="${TOOLS}/bin/pdp11-2bsd-cc"
# Links overlay programs (scripts/ovld.py) with COMPAT_DRIVER and the native ld.
readonly OVERLAY_DRIVER="${TOOLS}/bin/pdp11-2bsd-ovld"

readonly ALL_STAGES=(fetch binutils gcc apout simh image sysroot check_bfd hello
  run_apout run_guest)
readonly EXPECTED_OUTPUT="hello, world"
readonly ABI_LEVELS="O0 O1 O2 Os"

err() {
  echo "build.sh: $*" >&2
}

die() {
  err "$@"
  exit 1
}

# Check a file against a SHA-256 hash; returns nonzero on a mismatch.
hash_matches() {
  local -r path="$1"
  local -r hash="$2"
  [[ -f "${path}" ]] && echo "${hash}  ${path}" | sha256sum --check --status
}

# Download a file unless a copy with the expected hash is already present.
# Resume a partial copy first; if that fails or the hash is still wrong (a stale
# file under the same name), download it again from scratch.
fetch_file() {
  local -r url="$1"
  local -r path="$2"
  local -r hash="$3"
  local -r curl_flags=(-fsSL --retry 5 --connect-timeout 30)
  if hash_matches "${path}" "${hash}"; then
    return 0
  fi
  mkdir -p "$(dirname "${path}")"
  if [[ -f "${path}" ]]; then
    curl "${curl_flags[@]}" -C - -o "${path}" "${url}" \
      || echo "build.sh: resume failed: ${path}" >&2
    if hash_matches "${path}" "${hash}"; then
      return 0
    fi
    echo "build.sh: bad SHA-256, downloading again: ${path}" >&2
    rm -f "${path}"
  fi
  curl "${curl_flags[@]}" -o "${path}" "${url}"
  hash_matches "${path}" "${hash}" || die "bad SHA-256: ${path}"
}

# Link objects against a sysroot's crt0 and libc and check the a.out magic.
# Arguments: sysroot, ld flag, magic number, output file, objects...
link_native() {
  local -r sysroot="$1"
  local -r flag="$2"
  local -r magic="$3"
  local -r output="$4"
  shift 4
  local libgcc actual
  libgcc="$("${TOOLS}/bin/${TARGET}-gcc" -print-libgcc-file-name)"
  "${TOOLS}/bin/${TARGET}-ld" "${flag}" -o "${output}" \
    "${sysroot}/lib/crt0.o" "$@" -L"${sysroot}/cross" -lc "${libgcc}" -lc
  actual="$(od -An -o -N2 "${output}" | tr -d ' ')"
  [[ "${actual}" == "00${magic}" ]] \
    || die "${output}: magic ${actual}, expected ${magic}"
}

# Run scripts/remote.py, which reads PDP11_USER and PDP11_PASSWORD.
remote() {
  python3 "${REPO}/scripts/remote.py" "$@"
}

# Run a test driver in test/harness, which imports modules from scripts and from
# test/harness. Arguments: driver name without .py, its arguments...
harness() {
  local -r name="$1"
  shift
  PYTHONPATH="${HARNESS_PATH}" python3 "${HARNESS}/${name}.py" "$@"
}

# Make a scratch copy of the patch level 457 image in a directory, with an empty
# second disk for transfers.
make_simh_scratch() {
  local -r image="$1"
  [[ -x "${PDP11_SIMH}" ]] || die "${PDP11_SIMH} not found: run stage simh"
  rm -rf "${image}"
  mkdir -p "${image}"
  cp --sparse=always "${IMAGES}/${IMAGE_457}" "${image}/${IMAGE_457}"
  cp "${IMAGES}/${TEST_INI}" "${image}/${TEST_INI}"
  cp "${HARNESS}/simh-scratch.ini" "${image}/scratch.ini"
  : >"${image}/transfer.dsk"
}

# Stage definitions.
# shellcheck source=stages/toolchain.sh
source "${REPO}/stages/toolchain.sh"
# shellcheck source=stages/abi.sh
source "${REPO}/stages/abi.sh"
# shellcheck source=stages/compat.sh
source "${REPO}/stages/compat.sh"
# shellcheck source=stages/torture.sh
source "${REPO}/stages/torture.sh"
# shellcheck source=ports/kilo/stages.sh
source "${REPO}/ports/kilo/stages.sh"
# shellcheck source=ports/dash/stages.sh
source "${REPO}/ports/dash/stages.sh"
# shellcheck source=ports/oksh/stages.sh
source "${REPO}/ports/oksh/stages.sh"

# Fail before a stage runs if it uses a machine setting that is empty. A stage
# uses a setting if its body names it.
check_stage_settings() {
  local -r stage="$1"
  local body
  body="$(declare -f "stage_${stage}")"
  if [[ "${body}" =~ HARDWARE_HOST[^S] && -z "${HARDWARE_HOST}" ]]; then
    die "stage ${stage} needs PDP11_HOST"
  fi
  if [[ "${body}" == *HARDWARE_HOSTS* && -z "${HARDWARE_HOSTS}" ]]; then
    die "stage ${stage} needs PDP11_HOSTS"
  fi
}

run_stage() {
  local -r stage="$1"
  echo "=== ${stage}"
  "stage_${stage}"
  mkdir -p "${BUILD}"
  touch "${BUILD}/.done-${stage}"
}

main() {
  local stage
  if (($# > 0)); then
    for stage in "$@"; do
      declare -F "stage_${stage}" >/dev/null || die "unknown stage: ${stage}"
      check_stage_settings "${stage}"
    done
    for stage in "$@"; do
      run_stage "${stage}"
    done
    return 0
  fi
  for stage in "${ALL_STAGES[@]}"; do
    if [[ -e "${BUILD}/.done-${stage}" ]]; then
      echo "=== ${stage}: already done"
    else
      run_stage "${stage}"
    fi
  done
}

main "$@"
