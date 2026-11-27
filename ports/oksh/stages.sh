# shellcheck shell=bash
# Stages that build and test oksh. Sourced by build.sh.

readonly OKSH="oksh-7.9"
readonly OKSH_SHA256="51b2d92515950c959dbf24f6fc33336db8c0526c2a50fee4ca598a18a6114a49"

# Build oksh with emacs line editing, linked with overlays. configure
# runs a test program, so it is skipped, and ports/oksh/pconfig.h replaces its own.
stage_oksh() {
  local -r oksh_dir="${BUILD}/oksh"
  fetch_file "https://github.com/ibara/oksh/releases/download/${OKSH}/${OKSH}.tar.gz" \
    "${DL}/oksh/${OKSH}.tar.gz" "${OKSH_SHA256}"
  rm -rf "${oksh_dir}"
  mkdir -p "${oksh_dir}"
  tar xzf "${DL}/oksh/${OKSH}.tar.gz" -C "${oksh_dir}" --strip-components=1
  patch -d "${oksh_dir}" -p1 --quiet <"${REPO}/ports/oksh/oksh.patch"
  (
    cd "${oksh_dir}"
    CC="${COMPAT_DRIVER}" CFLAGS="-Os -w -mcsv -DSMALL" ./configure --no-thanks
    cp "${REPO}/ports/oksh/pconfig.h" pconfig.h
    make -j"${JOBS}" CCLD="${OVERLAY_DRIVER} --verbose"
  ) >"${BUILD}/oksh.log" 2>&1 || die "oksh failed: ${BUILD}/oksh.log"
}

stage_oksh_test() {
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${BUILD}/oksh/oksh" \
    "${REPO}/ports/oksh/oksh_test.sh"
  remote sh "${HARDWARE_HOST}" "${REMOTE_DIR}" "chmod 755 oksh" \
    "./oksh oksh_test.sh" | grep -a '^oksh: ok' \
    || die "oksh test failed on ${HARDWARE_HOST}"
  harness okshtest "${HARDWARE_HOST}" "${REMOTE_DIR}"
}
