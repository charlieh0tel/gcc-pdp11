# Real hardware

## pdp1183

- 2.11BSD patch level 457, locally built kernel.
- `crt0.o` is identical to the sysroot (sum 42896). `libc.a` differs: 233412
  bytes, sum 49700, against 233788 bytes, sum 10297.
- GCC `hello.0410` and `hello.0411`, linked against the patch level 447 sysroot,
  print `hello, world` and exit 0. Guest `sum` values match the host.
- Native `cc` `hello` builds as 0407, 0410 (`-n`), and 0411 (`-i`) print
  `hello, world` and exit 0, on the machine and under apout.
- Assembly is in `test/pdp1183/`: `native.plain.s`, `native.opt.s`, `gcc.O1.s`.

| `hello` code generation | Native `cc -O`             | GCC `-O1`                    |
|-------------------------|----------------------------|------------------------------|
| Entry                   | `jsr r5,csv`               | `setd`, `seti`, `___main`    |
| Argument                | `mov $L4,(sp)`             | `mov $LC_0,-(sp)`, then pop  |
| Call                    | `jsr pc,*$_printf`         | `jsr pc,_printf`             |
| Return                  | `clr r0`, `jmp cret`       | `clr r0`, `rts pc`           |

- Text size: native 0410 3136 bytes, GCC 0410 3086 bytes. Data 328 and bss 40 in
  both. The native 0407 build is 3078 bytes, 58 less than native 0410. Cause not
  investigated.
- Native `.s` output has no `setd` or `seti` in `main`. GCC's `seti` is an
  added floating-point instruction, which matters on a machine with no FPU.
- `build.sh` stage `run_hardware` uploads and runs hello on both machines, using
  `scripts/remote.py`. Needs `PDP11_PASSWORD`.

## pdp1153

- Same patch level, `crt0.o`, and `libc.a` sums as `pdp1183`.
- GCC `hello.0410` and `hello.0411` print `hello, world` and exit 0. Guest `sum`
  values match the host.
- Native `.s` files and binaries are byte-identical to those from `pdp1183`.

## Patch level 457 libc

- `sysroot-457/lib` holds `crt0.o` and `libc.a` from `pdp1183`. `sysroot-457/cross`
  holds the `ranlib` copy of `libc.a`. No headers were pulled.
- Same 346 member names as patch level 447. `crt0.o` is identical.
- `objcopy` round trip with the patched BFD: 0 of 347 objects have changed
  relocations.
- GCC hello linked against it prints `hello, world` and exits 0 under apout and on
  both machines, as 0410 and 0411. Built in `build/457`, installed on the machines
  as `gcc457.hello.0410` and `gcc457.hello.0411`.
- `build.sh` builds this with stages `sysroot_457` and `hello_457`, as
  `hello457.0410` and `hello457.0411`.
- Stage `sysroot_457` copies the four native files from `PDP11_457_DIR` if set, or
  else fetches them from `PDP11_HOST`, and checks their SHA-256 either way.
