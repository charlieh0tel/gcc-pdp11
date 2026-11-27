# Run by the patched oksh on 2.11BSD. Each check prints on failure, and the last
# line is the summary that the test stage looks for.
failures=0

check() {
  if [ "$2" != "$3" ]; then
    echo "FAIL $1: got [$2], expected [$3]"
    failures=$((failures + 1))
  fi
}

check echo "$(echo hello)" hello
check arithmetic "$((6 * 7 + 100 / 3 - 1))" 74
check 64-bit "$(( (1 << 40) / 3 ))" 366503875925
check 64-bit-overflow "$((0x7fffffff + 1))" 2147483648
check negative "$((-7 % 3))" -1
check hex-base "$(typeset -i16 h=255; echo $h)" 16#ff

# Variable attributes above bit 15 of tbl.flag.
check right-justify "$(typeset -R5 r=ab; echo "[$r]")" "[   ab]"
check zero-fill "$(typeset -Z4 z=7; echo $z)" 0007
check left-justify "$(typeset -L3 l=abcdef; echo "[$l]")" "[abc]"
check upper-case "$(typeset -u u=abc; echo $u)" ABC
check lower-case "$(typeset -l v=ABC; echo $v)" abc
check read-only "$(readonly ro=1; (ro=2) 2>/dev/null; echo $ro)" 1

total=0
i=1
while [ "$i" -le 10 ]; do
  total=$((total + i))
  i=$((i + 1))
done
check while "$total" 55

double() {
  echo "$(($1 * 2))"
}
check function "$(double 21)" 42
returns() { return 7; }
returns
check return "$?" 7
check exit "$(./oksh -c 'exit 3'; echo $?)" 3

set -A list x y z
check array "${list[1]} ${#list[*]}" "y 3"
s="hello world"
check trim "${s%world}|${s#hello }|${#s}" "hello |world|11"
check double-bracket "$([[ abc == a* ]] && echo yes)" yes
check nested "$(echo a $(echo b $(echo c)))" "a b c"
check pipe "$(echo pipe | tr a-z A-Z)" PIPE
check subshell "$(cd /tmp && pwd)" /tmp
read line <<END
heredoc line
END
check heredoc "$line" "heredoc line"
check print "$(print -n a; print b)" ab
check external "$(/bin/echo external)" external
check export "$(VALUE=seen ./oksh -c 'echo $VALUE')" seen
caught=no
trap 'caught=yes' USR1
kill -USR1 $$
trap - USR1
check trap "$caught" yes
check ulimit "$(ulimit -a | wc -l | tr -d ' ')" 6

if [ "$failures" -eq 0 ]; then
  echo "oksh: ok"
else
  echo "oksh: $failures failed"
  exit 1
fi
