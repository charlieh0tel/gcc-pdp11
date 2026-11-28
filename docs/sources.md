# Sources

`build.sh` and the stage files check every download against a SHA-256.

| Item     | Version                                    | Source                                                |
|----------|--------------------------------------------|-------------------------------------------------------|
| binutils | 2.47                                       | GNU mirror, GPG signature good                        |
| GCC      | 16.2.0                                     | GNU mirror, GPG signature good                        |
| GCC deps | GMP, MPFR, MPC, ISL in the GCC source tree | `contrib/download_prerequisites`, checksums good      |
| apout    | `DoctorWkt/Apout` commit `e469976`         | GitHub source archive                                 |
| 2.11BSD  | w11 `211bsd_rpset.tgz` (RP06, 2019)        | `retro11.de/data/oc_w11/oskits/`, patch level 447     |
| SIMH     | `simh` 3.8.1-6.3                           | Debian package                                        |
| kilo     | `antirez/kilo` commit `323d93b`            | GitHub source archive                                 |
| dash     | 0.5.13.5                                   | gondor.apana.org.au/~herbert/dash                     |
| oksh     | 7.9                                        | `ibara/oksh` GitHub release                           |
| smoosh   | `mgree/smoosh` commit `cc67dbe`            | GitHub source archive, `tests` directory only         |

- Patch level 457 sysroot: `2.11BSD_patch457-sysroot.tar.xz` from
  `charlieh0tel/pdp11_stuff` release `bsd-pl457-r2`, built from TUHS tape 457.
  SHA-256 `d1b8e6309156937ecd6e128f2f7cc7ab1bf5a684214248068582de19de067791`.
  Holds `bin/ld`, `lib/crt0.o`, `lib/libc.a`, `usr/lib/libm.a`, and 253 headers
  with symlinks followed. The four binaries and all 253 headers match `pdp1183`.
  Stage `sysroot_457` also checks the SHA-256 of the four binaries.
- Patch level 457 SIMH image: `2.11BSD_patch457-default.ra92.xz` and `test.ini`
  from the same release, SHA-256
  `da1d88c55155c1009763b3d946cd3b719ebe8e7fcaa0d8bfecd3343965e5f58a` and
  `858b038dc000b331726f0b94fac64d5f6f5573df12bf37dde48c92655d12259a`. DEFAULT
  kernel, root with no password, accounts from the distribution only. Stage
  `image` unpacks it to `images/disk.ra92`. Stages `run_guest`, `abi_guest`,
  `torture_simh`, and `dash_smoosh` boot scratch copies on an 11/53 with
  `test/harness/simh-scratch.ini`.
