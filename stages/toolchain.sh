# shellcheck shell=bash
# Stages that build the toolchain, unpack the sysroot, and run hello. Sourced by
# build.sh.

stage_fetch() {
  fetch_file "${GNU_URL}/binutils/${BINUTILS}.tar.xz" \
    "${DL}/gnu/${BINUTILS}.tar.xz" "${BINUTILS_SHA256}"
  fetch_file "${GNU_URL}/gcc/${GCC}/${GCC}.tar.xz" \
    "${DL}/gnu/${GCC}.tar.xz" "${GCC_SHA256}"
  fetch_file "https://github.com/DoctorWkt/Apout/archive/${APOUT_COMMIT}.tar.gz" \
    "${DL}/apout/Apout-HEAD.tar.gz" "${APOUT_SHA256}"
  fetch_file "${RELEASE_500_URL}/${SYSROOT_500_TAR}" "${DL}/pl500/${SYSROOT_500_TAR}" \
    "${SYSROOT_500_SHA256}"
  fetch_file "${RELEASE_500_URL}/${IMAGE_500_XZ}" "${DL}/pl500/${IMAGE_500_XZ}" \
    "${IMAGE_500_SHA256}"
  fetch_file "${RELEASE_500_URL}/${TEST_INI}" "${DL}/pl500/${TEST_INI}" \
    "${TEST_INI_SHA256}"
  fetch_file "${RELEASE_500_URL}/${BUILD_SIMH}" "${DL}/pl500/${BUILD_SIMH}" \
    "${BUILD_SIMH_SHA256}"
  fetch_file "${RELEASE_500_URL}/${SIMH_COMMIT_FILE}" \
    "${DL}/pl500/${SIMH_COMMIT_FILE}" "${SIMH_COMMIT_SHA256}"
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

# Unpack the patch level 500 image, which is never modified.
stage_simh() {
  mkdir -p "${BUILD}"
  bash "${DL}/pl500/${BUILD_SIMH}" "$(<"${DL}/pl500/${SIMH_COMMIT_FILE}")" \
    "${SRC}/open-simh" "${PDP11_SIMH}" >"${BUILD}/simh.log" 2>&1 \
    || die "simh failed: ${BUILD}/simh.log"
}

stage_image() {
  mkdir -p "${IMAGES}"
  xz -dc "${DL}/pl500/${IMAGE_500_XZ}" >"${IMAGES}/${IMAGE_500}"
  cp "${DL}/pl500/${TEST_INI}" "${IMAGES}/${TEST_INI}"
}

# Make an archive of native libc.a usable with GNU ld, which rescans an archive
# until nothing more is pulled, where the native ld makes one pass.
# - Both findfp.o, with stdio, and fakcu.o, empty, define _cleanup, which exit.o
#   calls. A program can pull fakcu.o and, on a later pass, findfp.o: two
#   definitions. Without fakcu.o, every program gets findfp.o, about 1.3K more
#   text for a program without stdio.
# - Both pfcom.o, with floating point output, and fpfcom.o, without, define
#   __pfcom, which vfprintf.o between them calls. pfcom.o also defines fltused,
#   which acvt.o and ecvt.o, after fpfcom.o, refer to. Moving them to just before
#   pfcom.o makes their reference known when the first pass reaches it.
index_libc() {
  local -r archive="$1"
  local -r ar="${TOOLS}/bin/${TARGET}-ar"
  "${ar}" d "${archive}" fakcu.o
  "${ar}" mb pfcom.o "${archive}" acvt.o ecvt.o
  # ar exits 0 and moves nothing if a member is missing.
  [[ "$("${ar}" t "${archive}" | grep -A2 -x acvt.o)" \
    == $'acvt.o\necvt.o\npfcom.o' ]] || die "could not reorder ${archive}"
  "${TOOLS}/bin/${TARGET}-ranlib" "${archive}"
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

# Unpack the patch level 500 sysroot, check its native crt0.o, libc.a, libm.a,
# and ld, and index copies of the archives.
stage_sysroot() {
  rm -rf "${SYSROOT:?}"
  mkdir -p "${SYSROOT}/cross"
  tar xJf "${DL}/pl500/${SYSROOT_500_TAR}" -C "${SYSROOT}"
  local -r files=(lib/crt0.o lib/libc.a usr/lib/libm.a bin/ld)
  local -r hashes=("${CRT0_500_SHA256}" "${LIBC_500_SHA256}" "${LIBM_500_SHA256}"
    "${LD_500_SHA256}")
  local i
  for i in "${!files[@]}"; do
    hash_matches "${SYSROOT}/${files[i]}" "${hashes[i]}" \
      || die "${files[i]} is not the expected patch level 500 file"
  done
  cp "${SYSROOT}/lib/libc.a" "${SYSROOT}/usr/lib/"*.a "${SYSROOT}/cross/"
  index_libc "${SYSROOT}/cross/libc.a"
  # libdbm.a, liberrlst.a, and libstubs.a are each one a.out object, not an
  # archive; ld reads them as objects.
  local library
  for library in "${SYSROOT}/cross/"*.a; do
    cmp -s -n 8 "${library}" <(printf '!<arch>\n') || continue
    [[ "${library}" == "${SYSROOT}/cross/libc.a" ]] && continue
    "${TOOLS}/bin/${TARGET}-ranlib" "${library}"
  done
}

# Upload hello and run it on each machine.
stage_run_hardware() {
  local -r files=("${HELLO_DIR}/hello.0410" "${HELLO_DIR}/hello.0411")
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
  local -r image="${BUILD}/guest-simh"
  make_simh_scratch "${image}"
  python3 -I "${REPO}/scripts/guest.py" run "${image}" "${EXPECTED_OUTPUT}" \
    "${HELLO_DIR}/hello.0410" "${HELLO_DIR}/hello.0411"
}
