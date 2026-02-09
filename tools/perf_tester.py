#!/usr/bin/env python3
"""
UDP performance tester

Modes:
 - send: send valid CSV messages at controlled rate, report send throughput
 - rtt: send messages and wait for replies observed on the application's stdout to compute RTT distribution

Usage examples:
    python3 tools/perf_tester.py --mode rtt --host 127.0.0.1 --port 9000 --rate 10000 --duration 5 --app-path build/bin/app
    python3 tools/perf_tester.py --mode send --host 127.0.0.1 --port 9000 --rate 50000 --duration 10
"""
import argparse
import socket
import time
import threading
import statistics
import subprocess
import os
from collections import deque
import shutil


def make_csv_msg(seq, payload_size=0):
    # Use a minimal valid New order message: N,user,symbol,price,qty,side,userOrderId
    # We'll embed sequence+timestamp into the symbol field if payload_size allows, otherwise as trailing padding.
    ts = int(time.time() * 1e6)
    symbol = f"T{seq}:{ts}"
    # pad symbol to reach payload_size if requested
    if payload_size > 0:
        pad_len = max(0, payload_size - len(symbol))
        symbol = symbol + ("X" * pad_len)
    # price and qty kept small
    return f"N,1,{symbol},10,1,B,{seq}\n"


def sender(host, port, rate, duration, payload_size, mode, app_path=None, save_stdout_path=None):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.settimeout(0.5)
    addr = (host, port)

    interval = 1.0 / rate if rate > 0 else 0.0
    end_time = time.time() + duration
    seq = 0
    sent = 0
    recv = 0
    latencies = []
    send_ts = {}

    # If app_path provided, start the app and capture stdout
    app_proc = None
    stdout_queue = deque()
    stop_reader = threading.Event()
    out_file_handle = None
    def reader_thread(proc, q, stop_evt, fh):
        try:
            for line in proc.stdout:
                txt = line.rstrip('\n')
                q.append(txt)
                if fh is not None:
                    try:
                        fh.write(txt + "\n")
                        fh.flush()
                    except Exception:
                        pass
                if stop_evt.is_set():
                    break
        except Exception:
            pass

    if app_path:
        # prefer line-buffering via stdbuf if available
        cmd = [app_path]
        if not os.path.isabs(app_path) and os.path.exists(app_path):
            cmd = [app_path]
        # append ack-include flag
        cmd = cmd + ["--ack-include-symbol"]

        # try to use stdbuf -oL to force line buffering if available
        use_stdbuf = shutil.which('stdbuf') is not None
        if use_stdbuf:
            cmd = ['stdbuf', '-oL'] + cmd
        # prepare output file handle if requested
        if save_stdout_path:
            if not os.path.isabs(save_stdout_path):
                out_file = os.path.join('/tmp', save_stdout_path)
            else:
                out_file = save_stdout_path
            try:
                out_file_handle = open(out_file, 'w')
            except Exception as e:
                print(f"Could not open {out_file} for writing: {e}")
                out_file_handle = None

        app_proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
        t = threading.Thread(target=reader_thread, args=(app_proc, stdout_queue, stop_reader, out_file_handle), daemon=True)
        t.start()
        # give the app a moment to initialize its UDP socket
        time.sleep(0.05)

    # We only send UDP packets; replies are expected on the application's stdout

    next_send = time.time()
    recv_buf = {}

    while time.time() < end_time:
        now = time.time()
        if now < next_send:
            time.sleep(min(next_send - now, 0.001))
            continue

        seq += 1
        msg = make_csv_msg(seq, payload_size).encode('utf-8')
        send_ts[seq] = time.time()
        try:
            sock.sendto(msg, addr)
        except Exception as e:
            print('send error', e)
            break
        sent += 1
        if mode == 'rtt' and app_proc is not None:
            # consume any available stdout lines and compute latency using ACK messages only
            while stdout_queue:
                line = stdout_queue.popleft()
                parts = [p.strip() for p in line.split(',')]
                # Expect ACK format: A, <user>, <orderId>, <symbol>
                if len(parts) >= 4 and parts[0] == 'A':
                    sym = parts[-1]
                    if sym.startswith('T'):
                        try:
                            seq_str = sym[1:].split(':', 1)[0]
                            rseq = int(seq_str)
                            if rseq in send_ts:
                                recv_ts = time.time()
                                lat = (recv_ts - send_ts.pop(rseq)) * 1e6
                                latencies.append(lat)
                                recv += 1
                        except Exception:
                            pass

        # schedule next
        next_send += interval

    # Drain any remaining replies briefly
    if mode == 'rtt' and app_proc is not None:
        t_end = time.time() + 0.5
        while time.time() < t_end:
            if stdout_queue:
                line = stdout_queue.popleft()
                parts = [p.strip() for p in line.split(',')]
                if len(parts) >= 4 and parts[0] == 'A':
                    sym = parts[-1]
                    if sym.startswith('T'):
                        try:
                            seq_str = sym[1:].split(':', 1)[0]
                            rseq = int(seq_str)
                            if rseq in send_ts:
                                recv_ts = time.time()
                                lat = (recv_ts - send_ts.pop(rseq)) * 1e6
                                latencies.append(lat)
                                recv += 1
                        except Exception:
                            pass

    # stop reader and terminate app if started
    if app_proc is not None:
        stop_reader.set()
        try:
            app_proc.terminate()
        except Exception:
            pass
        if out_file_handle is not None:
            try:
                out_file_handle.close()
            except Exception:
                pass

    duration_actual = duration
    throughput = sent / duration_actual if duration_actual > 0 else 0

    print(f"Sent: {sent} packets in {duration_actual:.3f}s (avg {throughput:.2f} pkt/s)")
    if mode == 'rtt':
        lost = sent - recv
        loss_pct = (lost / sent) * 100.0 if sent > 0 else 0.0
        print(f"Received replies: {recv}, lost: {lost} ({loss_pct:.2f}%)")
        if latencies:
            latencies.sort()
            print(f"Latency us: min {min(latencies):.3f}, p50 {statistics.median(latencies):.3f}, p90 {percentile(latencies,90):.3f}, p99 {percentile(latencies,99):.3f}, max {max(latencies):.3f}")


def percentile(data, p):
    if not data:
        return 0.0
    k = (len(data)-1) * (p/100.0)
    f = int(k)
    c = min(f+1, len(data)-1)
    if f == c:
        return data[int(k)]
    d0 = data[f] * (c-k)
    d1 = data[c] * (k-f)
    return d0 + d1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--mode', choices=['send','rtt'], default='send')
    parser.add_argument('--host', default='127.0.0.1')
    parser.add_argument('--port', type=int, default=9000)
    parser.add_argument('--rate', type=float, default=1000.0, help='messages per second')
    parser.add_argument('--duration', type=float, default=5.0, help='seconds')
    parser.add_argument('--payload-size', type=int, default=0, help='extra payload size to pad messages')
    parser.add_argument('--app-path', type=str, default=None, help='path to the application to run and read stdout from (optional)')
    parser.add_argument('--save-stdout', type=str, default="perf-out.csv", help='if save-stdout is set, save the application stdout to this file (optional)')

    args = parser.parse_args()
    sender(args.host, args.port, args.rate, args.duration, args.payload_size, args.mode, app_path=args.app_path, save_stdout_path=args.save_stdout)


if __name__ == '__main__':
    main()
