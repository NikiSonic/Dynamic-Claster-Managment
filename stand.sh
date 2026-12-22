#!/bin/bash
# стенд: несколько узлов в фоне, логи и управление через папку logs/
#   ./stand.sh start [N]          поднять N узлов (5 по умолчанию) на портах 5000, 5001, ...
#   ./stand.sh add <порт>         поднять ещё один узел, он войдёт через 5000
#   ./stand.sh cmd <порт> <...>   набрать команду в консоли узла, например: cmd 5001 peers
#   ./stand.sh tail               смотреть все логи разом, ctrl+c чтобы перестать
#   ./stand.sh kill <порт>        убить узел через kill -9
#   ./stand.sh stop               всем сказать leave и остановить
#   KEY=secret ./stand.sh start   то же, но узлы запускаются с --key secret (работает и с add)

cd "$(dirname "$0")"
mkdir -p logs

# запустить один узел: порт и (необязательно) через кого входить
start_one() {
    local port=$1 join="" key=""
    [ -n "$2" ] && join="--join 127.0.0.1:$2"
    [ -n "$KEY" ] && key="--key $KEY"
    rm -f logs/$port.in
    mkfifo logs/$port.in
    ./build/node --port $port $join $key <> logs/$port.in > logs/$port.log 2>&1 &
    echo $! > logs/$port.pid
    echo "узел $port запущен, pid $!, лог logs/$port.log"
}

case "$1" in
start)
    n=${2:-5}
    rm -f logs/*.log
    start_one 5000
    for ((i = 1; i < n; i++)); do
        sleep 0.2
        start_one $((5000 + i)) 5000
    done
    ;;
add)
    start_one $2 5000
    ;;
cmd)
    port=$2; shift 2
    kill -0 $(cat logs/$port.pid 2>/dev/null) 2>/dev/null || { echo "узел $port не запущен"; exit 1; }
    before=$(wc -l < logs/$port.log)
    echo "$*" > logs/$port.in
    sleep 0.5
    tail -n +$((before + 1)) logs/$port.log
    ;;
tail)
    tail -f logs/*.log
    ;;
kill)
    kill -9 $(cat logs/$2.pid) && echo "узел $2 убит"
    rm -f logs/$2.pid logs/$2.in
    ;;
stop)
    for f in logs/*.pid; do
        port=$(basename $f .pid)
        kill -0 $(cat $f) 2>/dev/null && echo leave > logs/$port.in
    done
    sleep 0.5
    for f in logs/*.pid; do kill -9 $(cat $f) 2>/dev/null; done
    rm -f logs/*.pid logs/*.in
    echo "все остановлены"
    ;;
*)
    grep '^#   ' "$0" | sed 's/^#   //'
    ;;
esac
