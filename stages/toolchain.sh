# shellcheck shell=bash
# Stages that build the toolchain, pull the sysroots, and run hello. Sourced by
# build.sh.

stage_fetch() {
  fetch_file "${GNU_URL}/binutils/${BINUTILS}.tar.xz" \
    "${DL}/gnu/${BINUTILS}.tar.xz" "${BINUTILS_SHA256}"
  fetch_file "${GNU_URL}/gcc/${GCC}/${GCC}.tar.xz" \
    "${DL}/gnu/${GCC}.tar.xz" "${GCC_SHA256}"
  fetch_file "https://github.com/DoctorWkt/Apout/archive/${APOUT_COMMIT}.tar.gz" \
    "${DL}/apout/Apout-HEAD.tar.gz" "${APOUT_SHA256}"
  fetch_file "https://www.retro11.de/data/oc_w11/oskits/${KIT}" \
    "${DL}/kit/${KIT}" "${KIT_SHA256}"
  fetch_file "${RELEASE_457_URL}/${SYSROOT_457_TAR}" "${DL}/pl457/${SYSROOT_457_TAR}" \
    "${SYSROOT_457_SHA256}"
  fetch_file "${RELEASE_457_URL}/${IMAGE_457_XZ}" "${DL}/pl457/${IMAGE_457_XZ}" \
    "${IMAGE_457_SHA256}"
  fetch_file "${RELEASE_457_URL}/${TEST_INI}" "${DL}/pl457/${TEST_INI}" \
    "${TEST_INI_SHA256}"
}

stage_binutils() {
  rm -rf "${SRC:?}/${BINUTILS}" "${BUILD:?}/binutils"
  mkdir -p "${SRC}" "${BUILD}/binutils"
  tar xf "${DL}/gnu/${BINUTILS}.tar.xz" -C "${SRC}"
  local patch_file
  for patch_file in "${REPO}"/patches/binutils/*.patch; do
    patch -d "${SRC}/${BINUTILS}" -p1 --quiet <"${patch_file}"
  done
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
  local patch_file
  for patch_file in "${REPO}"/patches/gcc/*.patch; do
    patch -d "${SRC}/${GCC}" -p1 --quiet <"${patch_file}"
  done
  (
    cd "${SRC}/${GCC}"
    ./contrib/download_prerequisites
    cd "${BUILD}/gcc"
    PATH="${TOOLS_PATH}"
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
  patch -d "${SRC}/apout" -p1 --quiet <"${REPO}/patches/apout/max-args.patch"
  make -C "${SRC}/apout" -j"${JOBS}" >"${BUILD}/apout.log" 2>&1 \
    || die "apout failed: ${BUILD}/apout.log"
}

# Restore the working disks from the kit and the patch level 457 image, which
# are never modified.
stage_image() {
  mkdir -p "${IMAGES}"
  xz -dc "${DL}/pl457/${IMAGE_457_XZ}" >"${IMAGES}/${IMAGE_457}"
  cp "${DL}/pl457/${TEST_INI}" "${IMAGES}/${TEST_INI}"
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

# Make an archive of native libc.a usable with GNU ld, which rescans an archive
# until nothing more is pulled. In the native order, doprnt.o follows fakcu.o, so
# a program with sprintf and exit would pull the empty _cleanup in fakcu.o, then
# the real one in findiop.o through strout.o. Moving every member after fakcu.o to
# just before strout.o puts fakcu.o last, and keeps fltpr.o, doprnt.o, and
# ffltpr.o in order.
index_libc() {
  local -r archive="$1"
  local -a members
  mapfile -t members < <("${TOOLS}/bin/${TARGET}-ar" t "${archive}" \
    | sed '1,/^fakcu\.o$/d')
  "${TOOLS}/bin/${TARGET}-ar" mb strout.o "${archive}" "${members[@]}"
  "${TOOLS}/bin/${TARGET}-ranlib" "${archive}"
}

# Index a copy of libc.a, leaving the native archive as pulled.
stage_libc() {
  mkdir -p "${SYSROOT}/cross"
  cp "${SYSROOT}/lib/libc.a" "${SYSROOT}/cross/libc.a"
  index_libc "${SYSROOT}/cross/libc.a"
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
  mkdir -p "${HELLO_DIR}"
  for source in hello main_stub; do
    "${cc}" "${cflags[@]}" -c "${REPO}/test/${source}.c" -o "${HELLO_DIR}/${source}.o"
  done
  link_native "${SYSROOT}" -n 0410 "${HELLO_DIR}/hello.0410" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
  link_native "${SYSROOT}" -z 0411 "${HELLO_DIR}/hello.0411" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
}

# Unpack the patch level 457 sysroot, check its native crt0.o, libc.a, libm.a,
# and ld, and index copies of the archives.
stage_sysroot_457() {
  rm -rf "${SYSROOT_457:?}"
  mkdir -p "${SYSROOT_457}/cross"
  tar xJf "${DL}/pl457/${SYSROOT_457_TAR}" -C "${SYSROOT_457}"
  local -r files=(lib/crt0.o lib/libc.a usr/lib/libm.a bin/ld)
  local -r hashes=("${CRT0_457_SHA256}" "${LIBC_457_SHA256}" "${LIBM_457_SHA256}"
    "${LD_457_SHA256}")
  local i
  for i in "${!files[@]}"; do
    hash_matches "${SYSROOT_457}/${files[i]}" "${hashes[i]}" \
      || die "${files[i]} is not the expected patch level 457 file"
  done
  cp "${SYSROOT_457}/lib/libc.a" "${SYSROOT_457}/usr/lib/libm.a" \
    "${SYSROOT_457}/cross/"
  index_libc "${SYSROOT_457}/cross/libc.a"
  "${TOOLS}/bin/${TARGET}-ranlib" "${SYSROOT_457}/cross/libm.a"
}

stage_hello_457() {
  local -r output_dir="${BUILD}/457"
  mkdir -p "${output_dir}"
  link_native "${SYSROOT_457}" -n 0410 "${output_dir}/hello457.0410" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
  link_native "${SYSROOT_457}" -z 0411 "${output_dir}/hello457.0411" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
}

# Upload hello, linked against both libc versions, and run it on each machine.
stage_run_hardware() {
  local -r files=("${HELLO_DIR}/hello.0410" "${HELLO_DIR}/hello.0411"
    "${BUILD}/457/hello457.0410" "${BUILD}/457/hello457.0411")
  local host
  for host in ${HARDWARE_HOSTS}; do
    remote put "${host}" "${REMOTE_DIR}" "${files[@]}"
    remote run "${host}" "${REMOTE_DIR}" "${EXPECTED_OUTPUT}" "${files[@]}"
  done
}

stage_run_apout() {
  local magic output
  for magic in 0410 0411; do
    output="$(APOUT_ROOT="${SYSROOT}" "${SRC}/apout/apout" "${HELLO_DIR}/hello.${magic}")" \
      || die "hello.${magic}: nonzero exit under apout"
    [[ "${output}" == "${EXPECTED_OUTPUT}" ]] \
      || die "hello.${magic}: unexpected output under apout: ${output}"
    echo "apout hello.${magic}: ${output}"
  done
}

stage_run_guest() {
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  python3 -I "${REPO}/scripts/guest.py" run "${IMAGES}" "${EXPECTED_OUTPUT}" \
    "${HELLO_DIR}/hello.0410" "${HELLO_DIR}/hello.0411"
}
