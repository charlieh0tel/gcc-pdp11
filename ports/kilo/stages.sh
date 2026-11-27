# shellcheck shell=bash
# Stages that build and test the kilo editor. Sourced by build.sh.

readonly KILO_COMMIT="323d93b29bd89a2cb446de90c4ed4fea1764176e"
readonly KILO_SHA256="79e62c23fdf369fa0cbbeaab9fd8ae2848dcc0156faf6efc89ea274528b39723"

# Build the kilo editor with the compat driver at each optimization level.
stage_kilo() {
  local -r kilo_dir="${BUILD}/kilo"
  local level
  fetch_file "https://github.com/antirez/kilo/archive/${KILO_COMMIT}.tar.gz" \
    "${DL}/kilo/kilo-${KILO_COMMIT}.tar.gz" "${KILO_SHA256}"
  rm -rf "${SRC:?}/kilo" "${kilo_dir}"
  mkdir -p "${SRC}/kilo" "${kilo_dir}"
  tar xzf "${DL}/kilo/kilo-${KILO_COMMIT}.tar.gz" -C "${SRC}/kilo" --strip-components=1
  patch -d "${SRC}/kilo" -p1 --quiet <"${REPO}/ports/kilo/kilo.patch"
  for level in ${ABI_LEVELS}; do
    "${COMPAT_DRIVER}" "-${level}" -Wall -Wextra -Wno-char-subscripts \
      -Wno-unterminated-string-initialization -o "${kilo_dir}/kilo-${level}" \
      "${SRC}/kilo/kilo.c"
  done
  "${COMPAT_DRIVER}" -Os -Wl,-n -w -o "${kilo_dir}/kilo-0410" "${SRC}/kilo/kilo.c"
}

# Edit a file with each kilo binary in a telnet session on a real machine.
stage_kilo_test() {
  harness kilotest "${HARDWARE_HOST}" "${REMOTE_DIR}" \
    "${BUILD}"/kilo/kilo-*
}
