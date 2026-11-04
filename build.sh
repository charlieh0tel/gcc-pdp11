#!/bin/bash
#
# Build the pdp11-aout toolchain and run hello on apout and a 2.11BSD guest.
#
# Usage: build.sh [STAGE...]
#
# With no arguments, runs every stage not yet completed. Named stages always
# run. PDP11_ROOT sets the output directory; the default is this directory.
#
# Requires: gcc, g++, make, curl, patch, python3, and pdp11 (from the simh
# package).

set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly REPO
readonly ROOT="${PDP11_ROOT:-${REPO}}"
readonly TOOLS="${ROOT}/tools"
readonly SRC="${ROOT}/src"
readonly BUILD="${ROOT}/build"
readonly DL="${ROOT}/dl"
readonly IMAGES="${ROOT}/images"
readonly SYSROOT="${ROOT}/sysroot"
readonly TEST="${ROOT}/test"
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
readonly KIT="211bsd_rpset.tgz"
readonly KIT_SHA256="91737bebeb6c3c909b3b09b94741bf5b6d3042976902100d3a7d60511eb2f6f7"
readonly DISK="211bsd_rp.dsk"
readonly DISK_SHA256="570ef17586bc1ee6ac72a752db9eea4f8aa944a59d4b03869c3bf71178a158d5"

readonly ALL_STAGES=(fetch binutils gcc apout image sysroot check_bfd libc hello
  run_apout run_guest)
readonly EXPECTED_OUTPUT="hello, world"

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
fetch_file() {
  local -r url="$1"
  local -r path="$2"
  local -r hash="$3"
  if hash_matches "${path}" "${hash}"; then
    return 0
  fi
  mkdir -p "$(dirname "${path}")"
  curl -fsSL -C - --retry 5 --connect-timeout 30 -o "${path}" "${url}"
  hash_matches "${path}" "${hash}" || die "bad SHA-256: ${path}"
}

stage_fetch() {
  fetch_file "${GNU_URL}/binutils/${BINUTILS}.tar.xz" \
    "${DL}/gnu/${BINUTILS}.tar.xz" "${BINUTILS_SHA256}"
  fetch_file "${GNU_URL}/gcc/${GCC}/${GCC}.tar.xz" \
    "${DL}/gnu/${GCC}.tar.xz" "${GCC_SHA256}"
  fetch_file "https://github.com/DoctorWkt/Apout/archive/${APOUT_COMMIT}.tar.gz" \
    "${DL}/apout/Apout-HEAD.tar.gz" "${APOUT_SHA256}"
  fetch_file "https://www.retro11.de/data/oc_w11/oskits/${KIT}" \
    "${DL}/kit/${KIT}" "${KIT_SHA256}"
}

stage_binutils() {
  rm -rf "${SRC:?}/${BINUTILS}" "${BUILD:?}/binutils"
  mkdir -p "${SRC}" "${BUILD}/binutils"
  tar xf "${DL}/gnu/${BINUTILS}.tar.xz" -C "${SRC}"
  patch -d "${SRC}/${BINUTILS}" -p1 --quiet \
    <"${REPO}/patches/binutils-2.47-pdp11-local-relocs.patch"
  (
    cd "${BUILD}/binutils"
    "${SRC}/${BINUTILS}/configure" --target="${TARGET}" --prefix="${TOOLS}" \
      --disable-nls --disable-werror --disable-gdb --disable-gdbserver \
      --disable-sim --disable-gprofng MAKEINFO=true
    make -j"${JOBS}" MAKEINFO=true
    make install MAKEINFO=true
  ) >"${BUILD}/binutils.log" 2>&1 || die "binutils failed: ${BUILD}/binutils.log"
}

stage_gcc() {
  rm -rf "${SRC:?}/${GCC}" "${BUILD:?}/gcc"
  mkdir -p "${SRC}" "${BUILD}/gcc"
  tar xf "${DL}/gnu/${GCC}.tar.xz" -C "${SRC}"
  (
    cd "${SRC}/${GCC}"
    ./contrib/download_prerequisites
    cd "${BUILD}/gcc"
    PATH="${TOOLS}/bin:${PATH}"
    "${SRC}/${GCC}/configure" --target="${TARGET}" --prefix="${TOOLS}" \
      --enable-languages=c --without-headers --with-gnu-as --with-gnu-ld \
      --disable-nls --disable-shared --disable-threads --disable-libssp \
      --disable-libgomp --disable-libquadmath --disable-libatomic \
      --disable-multilib MAKEINFO=true
    make -j"${JOBS}" MAKEINFO=true
    make install MAKEINFO=true
  ) >"${BUILD}/gcc.log" 2>&1 || die "gcc failed: ${BUILD}/gcc.log"
}

stage_apout() {
  rm -rf "${SRC:?}/apout"
  mkdir -p "${SRC}/apout" "${BUILD}"
  tar xzf "${DL}/apout/Apout-HEAD.tar.gz" -C "${SRC}/apout" --strip-components=1
  make -C "${SRC}/apout" -j"${JOBS}" >"${BUILD}/apout.log" 2>&1 \
    || die "apout failed: ${BUILD}/apout.log"
}

# Restore the working disk from the kit, which is never modified.
stage_image() {
  mkdir -p "${IMAGES}"
  tar xzf "${DL}/kit/${KIT}" -C "${IMAGES}"
  hash_matches "${IMAGES}/${DISK}" "${DISK_SHA256}" \
    || die "bad SHA-256: ${IMAGES}/${DISK}"
  cp "${REPO}/scripts/simh.ini" "${IMAGES}/simh.ini"
}

stage_sysroot() {
  local -r archive="${BUILD}/sysroot.tar.Z"
  mkdir -p "${BUILD}"
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  python3 -I "${REPO}/scripts/guest.py" pull "${IMAGES}" "${archive}"
  rm -rf "${SYSROOT:?}"
  mkdir -p "${SYSROOT}"
  gzip -dc "${archive}" | tar xf - -C "${SYSROOT}" --no-same-owner
  chmod -R u+rwX "${SYSROOT}"
}

# Index a copy of libc.a, leaving the native archive as pulled.
stage_libc() {
  mkdir -p "${SYSROOT}/cross"
  cp "${SYSROOT}/lib/libc.a" "${SYSROOT}/cross/libc.a"
  "${TOOLS}/bin/${TARGET}-ranlib" "${SYSROOT}/cross/libc.a"
}

# Check that objcopy preserves the relocations of a native object.
stage_check_bfd() {
  local -r output="${BUILD}/crt0-objcopy.o"
  "${TOOLS}/bin/${TARGET}-objcopy" "${SYSROOT}/lib/crt0.o" "${output}"
  cmp "${SYSROOT}/lib/crt0.o" "${output}" \
    || die "objcopy changed the native crt0.o"
}

stage_hello() {
  local -r cc="${TOOLS}/bin/${TARGET}-gcc"
  local gcc_include libgcc source
  gcc_include="$("${cc}" -print-file-name=include)"
  libgcc="$("${cc}" -print-libgcc-file-name)"
  local -r cflags=(-std=gnu89 -O1 -fno-builtin -nostdinc
    -isystem "${SYSROOT}/usr/include" -isystem "${gcc_include}")
  mkdir -p "${TEST}"
  for source in hello main_stub; do
    "${cc}" "${cflags[@]}" -c "${REPO}/test/${source}.c" -o "${TEST}/${source}.o"
  done
  link_hello "${libgcc}" -n 0410
  link_hello "${libgcc}" -z 0411
}

# Link one hello variant and check its a.out magic number.
link_hello() {
  local -r libgcc="$1"
  local -r flag="$2"
  local -r magic="$3"
  local -r output="${TEST}/hello.${magic}"
  "${TOOLS}/bin/${TARGET}-ld" "${flag}" -o "${output}" \
    "${SYSROOT}/lib/crt0.o" "${TEST}/hello.o" "${TEST}/main_stub.o" \
    -L"${SYSROOT}/cross" -lc "${libgcc}" -lc
  local actual
  actual="$(od -An -o -N2 "${output}" | tr -d ' ')"
  [[ "${actual}" == "00${magic}" ]] \
    || die "${output}: magic ${actual}, expected ${magic}"
}

stage_run_apout() {
  local magic output
  for magic in 0410 0411; do
    output="$(APOUT_ROOT="${SYSROOT}" "${SRC}/apout/apout" "${TEST}/hello.${magic}")" \
      || die "hello.${magic}: nonzero exit under apout"
    [[ "${output}" == "${EXPECTED_OUTPUT}" ]] \
      || die "hello.${magic}: unexpected output under apout: ${output}"
    echo "apout hello.${magic}: ${output}"
  done
}

stage_run_guest() {
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  python3 -I "${REPO}/scripts/guest.py" run "${IMAGES}" "${EXPECTED_OUTPUT}" \
    "${TEST}/hello.0410" "${TEST}/hello.0411"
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
