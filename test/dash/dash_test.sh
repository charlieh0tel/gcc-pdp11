# Run by the patched dash on 2.11BSD. Each check prints on failure, and the last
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
check long-arithmetic "$((70000 * 10))" 700000
check negative "$((-5 % 3))" -2
check shift "$((1 << 20))" 1048576

total=0
i=1
while [ "$i" -le 10 ]; do
  total=$((total + i))
  i=$((i + 1))
done
check while "$total" 55

list=
for word in one two three; do
  list="$list$word."
done
check for "$list" one.two.three.

double() {
  echo "$(($1 * 2))"
}
check function "$(double 21)" 42

case hello.c in
  *.o) kind=object ;;
  *.c) kind=source ;;
  *) kind=other ;;
esac
check case "$kind" source

value=abcdef
check strip-suffix "${value%def}" abc
check strip-prefix "${value#abc}" def
check length "${#value}" 6
check default "${missing:-fallback}" fallback

check pipeline "$(echo one two three | wc -w | tr -d ' ')" 3
check nested "$(echo "$(echo "$(echo deep)")")" deep

rm -f dash_out.txt
echo first > dash_out.txt
echo second >> dash_out.txt
check redirect "$(cat dash_out.txt | wc -l | tr -d ' ')" 2
read -r line < dash_out.txt
check read "$line" first

here=$(cat <<HERE
value is $total
HERE
)
check heredoc "$here" "value is 55"

: > dash_glob_a.tmp
: > dash_glob_b.tmp
check glob "$(echo dash_glob_*.tmp)" "dash_glob_a.tmp dash_glob_b.tmp"
check class "$(echo dash_glob_[[:alpha:]].tmp)" "dash_glob_a.tmp dash_glob_b.tmp"
rm -f dash_glob_a.tmp dash_glob_b.tmp dash_out.txt

false || status=$?
check status "$status" 1
check subshell "$(x=1; (x=2); echo "$x")" 1
check test-file "$([ -f /bin/sh ] && echo yes)" yes
check test-dir "$([ -d /nonexistent ] || echo no)" no
check test-read "$([ -r /etc/passwd ] && echo yes)" yes
check printf "$(printf '%05d|%s|%x' 42 str 255)" "00042|str|ff"
check external "$(/bin/echo external)" external
check background "$(sleep 0 & wait $!; echo $?)" 0
check export "$(VALUE=seen /bin/sh -c 'echo $VALUE')" seen
caught=no
trap 'caught=yes' USR1
kill -USR1 $$
trap - USR1
check trap "$caught" yes
check signal-number "$(kill -l 30)" USR1
check set "$(set -- a b c; echo $# $2)" "3 b"

if [ "$failures" -eq 0 ]; then
  echo "dash: ok"
else
  echo "dash: $failures failed"
  exit 1
fi
