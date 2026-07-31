#!/usr/bin/env python3
"""
Generate realistic log files in multiple formats for local testing.
"""

import argparse
import random
import os
from datetime import datetime, timedelta

def get_random_ip(rng):
    """Generates a random IP address from a private subnet."""
    subnet = rng.choice(["10", "172", "192"])
    if subnet == "10":
        return f"10.{rng.randint(0, 255)}.{rng.randint(0, 255)}.{rng.randint(1, 254)}"
    elif subnet == "172":
        return f"172.{rng.randint(16, 31)}.{rng.randint(0, 255)}.{rng.randint(1, 254)}"
    else:
        return f"192.168.{rng.randint(0, 255)}.{rng.randint(1, 254)}"

def generate_apache_logs(rng, num_lines, out_file):
    """Generates Apache Access logs (Combined format)."""
    methods = ["GET"] * 60 + ["POST"] * 20 + ["PUT"] * 10 + ["DELETE"] * 5 + ["PATCH"] * 5
    paths = [
        "/api/users", "/api/products", "/login", "/dashboard", "/health", 
        "/static/js/app.js", "/static/css/style.css", "/images/logo.png",
        "/api/orders", "/api/cart", "/logout", "/profile", "/settings",
        "/api/v1/status", "/admin", "/favicon.ico", "/index.html", "/",
        "/about", "/contact", "/api/search", "/api/recommendations",
        "/static/fonts/roboto.woff2", "/images/banner.jpg", "/blog",
        "/blog/post-1", "/blog/post-2", "/api/reviews", "/checkout", "/success"
    ]
    
    # Match required status code distribution
    status_codes = [200]*120 + [201]*10 + [301]*6 + [302]*10 + [304]*10 + \
                   [400]*10 + [401]*6 + [403]*6 + [404]*14 + [500]*6 + [502]*2 + [503]*1
    
    user_agents = [
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/91.0.4472.124 Safari/537.36",
        "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/14.1.1 Safari/605.1.15",
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:89.0) Gecko/20100101 Firefox/89.0",
        "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/92.0.4515.107 Safari/537.36",
        "Mozilla/5.0 (iPhone; CPU iPhone OS 14_6 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/14.0 Mobile/15E148 Safari/604.1",
        "Mozilla/5.0 (iPad; CPU OS 14_6 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/14.0 Mobile/15E148 Safari/604.1",
        "Mozilla/5.0 (Android 11; Mobile; rv:68.0) Gecko/68.0 Firefox/88.0",
        "curl/7.64.1",
        "PostmanRuntime/7.28.1",
        "python-requests/2.25.1"
    ]
    referrers = ["-", "http://example.com", "https://google.com", "https://bing.com", "http://example.com/login", "http://example.com/dashboard"]

    current_time = datetime(2023, 10, 10, 12, 0, 0)
    
    with open(out_file, 'w', buffering=8192) as f:
        for _ in range(num_lines):
            ip = get_random_ip(rng)
            time_str = current_time.strftime("%d/%b/%Y:%H:%M:%S -0700")
            method = rng.choice(methods)
            path = rng.choice(paths)
            status = rng.choice(status_codes)
            size = rng.randint(100, 50000)
            referrer = rng.choice(referrers)
            ua = rng.choice(user_agents)
            
            log_line = f'{ip} - frank [{time_str}] "{method} {path} HTTP/1.1" {status} {size} "{referrer}" "{ua}"\n'
            f.write(log_line)
            
            current_time += timedelta(seconds=rng.randint(0, 3))

def generate_hdfs_logs(rng, num_lines, out_file):
    """Generates HDFS logs."""
    levels = ["INFO"] * 70 + ["WARN"] * 20 + ["ERROR"] * 10
    components = ["dfs.DataNode", "dfs.FSNamesystem", "dfs.DataNode$PacketResponder", "dfs.DataNode$DataXceiver", "dfs.DataBlockScanner"]
    
    current_time = datetime(2008, 11, 9, 20, 35, 18)
    
    with open(out_file, 'w', buffering=8192) as f:
        for _ in range(num_lines):
            time_str = current_time.strftime("%y%m%d %H%M%S")
            pid = rng.randint(100, 99999)
            level = rng.choice(levels)
            comp = rng.choice(components)
            blk_id = f"blk_{'-' if rng.random() > 0.5 else ''}{rng.randint(1000000, 9999999999999999)}"
            ip1 = get_random_ip(rng)
            ip2 = get_random_ip(rng)
            
            if comp == "dfs.DataNode$DataXceiver":
                msg = f"Receiving block {blk_id} src: /{ip1}:{rng.randint(1024, 65535)} dest: /{ip2}:{rng.randint(1024, 65535)}"
            elif comp == "dfs.FSNamesystem":
                msg = f"BLOCK* NameSystem.allocateBlock: /user/hadoop/file-{rng.randint(1,100)}.txt. {blk_id}"
            elif comp == "dfs.DataNode$PacketResponder":
                msg = f"PacketResponder {rng.randint(0, 2)} for block {blk_id} terminating"
            elif comp == "dfs.DataBlockScanner":
                msg = f"Verification succeeded for {blk_id}"
            else:
                msg = f"Starting thread to transfer block {blk_id} to {ip1}:{rng.randint(1024, 65535)}"
                
            log_line = f"{time_str} {pid} {level} {comp}: {msg}\n"
            f.write(log_line)
            
            current_time += timedelta(seconds=rng.randint(0, 3))

def generate_syslog_logs(rng, num_lines, out_file):
    """Generates Linux syslog logs."""
    hostnames = ["combo", "node1", "server-01", "web-prod-03", "db-primary", "cache-node"]
    processes = ["sshd", "CRON", "systemd", "kernel", "NetworkManager", "sudo"]
    
    current_time = datetime(2023, 6, 14, 15, 16, 1)
    
    with open(out_file, 'w', buffering=8192) as f:
        for _ in range(num_lines):
            time_str = current_time.strftime("%b %d %H:%M:%S")
            host = rng.choice(hostnames)
            proc = rng.choice(processes)
            pid = rng.randint(100, 30000)
            
            if proc == "sshd":
                msgs = [
                    f"Accepted publickey for root from {get_random_ip(rng)} port {rng.randint(1024, 65535)} ssh2",
                    f"Disconnected from user root {get_random_ip(rng)} port {rng.randint(1024, 65535)}",
                    f"pam_unix(sshd:auth): authentication failure; logname= uid=0 euid=0 tty=ssh ruser= rhost={get_random_ip(rng)}",
                    f"Failed password for invalid user admin from {get_random_ip(rng)} port {rng.randint(1024, 65535)} ssh2"
                ]
                msg = rng.choice(msgs)
                proc_str = f"{proc}[{pid}]"
            elif proc == "CRON":
                msg = f"pam_unix(cron:session): session opened for user root by (uid=0)"
                proc_str = f"{proc}[{pid}]"
            elif proc == "systemd":
                msg = rng.choice([
                    "Started Session 42 of user root.",
                    "Starting Cleanup of Temporary Directories...",
                    "Reached target Network is Online."
                ])
                proc_str = f"{proc}[1]"
            elif proc == "kernel":
                msg = rng.choice([
                    "eth0: link up, 1000Mbps, full-duplex, lpa 0x1C5E",
                    "TCP: request_sock_TCP: Possible SYN flooding on port 80. Sending cookies.",
                    "Out of memory: Kill process 1234 (python) score 456 or sacrifice child"
                ])
                proc_str = "kernel:"
            elif proc == "NetworkManager":
                msg = f"<info>  [{rng.randint(1000000000, 1999999999)}] device (eth0): state change: activated -> deactivating (reason 'user-requested', sys-iface-state: 'managed')"
                proc_str = f"{proc}[{pid}]"
            else: # sudo
                msg = f"  ubuntu : TTY=pts/0 ; PWD=/home/ubuntu ; USER=root ; COMMAND=/bin/su"
                proc_str = f"{proc}[{pid}]"
                
            log_line = f"{time_str} {host} {proc_str}: {msg}\n"
            f.write(log_line)
            
            current_time += timedelta(seconds=rng.randint(0, 3))

def generate_generic_logs(rng, num_lines, out_file):
    """Generates generic format logs with response times."""
    levels = ["INFO", "WARN", "ERROR", "DEBUG"]
    threads = ["main", "RequestHandler-42", "WorkerPool-1", "Async-Thread-3", "MetricsThread"]
    
    current_time = datetime(2023, 10, 10, 13, 55, 36, 123000)
    
    with open(out_file, 'w', buffering=8192) as f:
        for i in range(num_lines):
            time_str = current_time.strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
            level = rng.choice(levels)
            thread = rng.choice(threads)
            
            if rng.random() < 0.8:
                resp_time = round(rng.uniform(1.0, 500.0), 1)
                req_id = f"{rng.randint(100000, 999999):x}"
                msg = f"Processing request id={req_id} response_time={resp_time}ms"
            else:
                msgs = [
                    "Initializing application components...",
                    "Database connection pool successfully established.",
                    "Cache hit ratio fell below threshold.",
                    "User authentication successful.",
                    "Failed to parse incoming payload."
                ]
                msg = rng.choice(msgs)
                
            log_line = f"{time_str} [{level}] [{thread}] {msg}\n"
            f.write(log_line)
            
            current_time += timedelta(milliseconds=rng.randint(1, 3000))

def main():
    parser = argparse.ArgumentParser(description="Generate sample log files for testing.")
    parser.add_argument("--format", choices=["apache", "hdfs", "syslog", "generic"], default="apache",
                        help="Log format to generate (default: apache)")
    parser.add_argument("--lines", type=int, default=100000,
                        help="Number of lines to generate (default: 100000)")
    parser.add_argument("--output", type=str, default="",
                        help="Output file path (default: datasets/sample_<format>.log)")
    parser.add_argument("--seed", type=int, default=42,
                        help="Random seed for reproducibility (default: 42)")
    
    args = parser.parse_args()
    
    # Set default output if not provided
    if not args.output:
        # Create datasets directory if it doesn't exist
        base_dir = os.path.dirname(os.path.abspath(__file__))
        datasets_dir = os.path.join(base_dir, "datasets")
        os.makedirs(datasets_dir, exist_ok=True)
        args.output = os.path.join(datasets_dir, f"sample_{args.format}.log")
    else:
        # Ensure directory for custom output path exists
        out_dir = os.path.dirname(os.path.abspath(args.output))
        if out_dir:
            os.makedirs(out_dir, exist_ok=True)
            
    print(f"Generating {args.lines} lines of {args.format} logs to {args.output}...")
    
    rng = random.Random(args.seed)
    
    if args.format == "apache":
        generate_apache_logs(rng, args.lines, args.output)
    elif args.format == "hdfs":
        generate_hdfs_logs(rng, args.lines, args.output)
    elif args.format == "syslog":
        generate_syslog_logs(rng, args.lines, args.output)
    elif args.format == "generic":
        generate_generic_logs(rng, args.lines, args.output)
        
    print("Log generation complete.")

if __name__ == "__main__":
    main()
