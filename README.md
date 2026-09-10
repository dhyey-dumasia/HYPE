Run this in terminal:
# Apache (10M lines) — will be the largest file (~2 GB)
python generate_sample_logs.py --format apache --lines 10000000
# Generic (10M lines) — ~950 MB
python generate_sample_logs.py --format generic --lines 10000000
# HDFS (10M lines) — ~1.2 GB
python generate_sample_logs.py --format hdfs --lines 10000000
# Syslog (10M lines) — ~1.1 GB
python generate_sample_logs.py --format syslog --lines 10000000
.\log_analytics.exe datasets\sample_apache.log apache
.\log_analytics.exe datasets\sample_generic.log generic

<div align="center">

# ⚡ HYPE — High-Throughput Log Stream Parser & Analytics Engine

**GPU-accelerated log analytics powered by CUDA C++**

[![CUDA](https://img.shields.io/badge/CUDA-13.3-76B900?style=for-the-badge&logo=nvidia&logoColor=white)](https://developer.nvidia.com/cuda-toolkit)
[![C++17](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/17)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)](LICENSE)

*Parse millions of log records per second using massively parallel GPU kernels*

---

</div>

## 🏗️ Architecture

```
┌──────────────────────────────────────────────────────────────┐
│                        CPU (Host)                            │
│                                                              │
│   ┌──────────────────┐       ┌──────────────────────────┐    │
│   │  Log Generator   │       │     Log File Parser      │    │
│   │  (synthetic)     │       │  Apache │ HDFS │ Syslog  │    │
│   └────────┬─────────┘       └────────────┬─────────────┘    │
│            │                              │                  │
│            └──────────┬───────────────────┘                  │
│                       ▼                                      │
│              ┌──────────────────┐                            │
│              │  LogSoA (SoA)    │   Structure-of-Arrays      │
│              │  ids[]           │   for coalesced GPU        │
│              │  levels[]        │   memory access            │
│              │  response_times[]│                            │
│              └────────┬─────────┘                            │
└───────────────────────┼──────────────────────────────────────┘
                        │ H2D Transfer (cudaMemcpy)
┌───────────────────────┼──────────────────────────────────────┐
│                       ▼            GPU (Device)              │
│              ┌──────────────────┐                            │
│              │ analyzeLogsKernel│  1 thread per log record   │
│              │                  │  256 threads/block         │
│              │  • atomicAdd     │  Coalesced global reads    │
│              │    error_count   │                            │
│              │    warn_count    │                            │
│              │    response_sum  │                            │
│              └────────┬─────────┘                            │
└───────────────────────┼──────────────────────────────────────┘
                        │ D2H Transfer (3 scalars)
                        ▼
                 Analytics Results
```

## ✨ Features

- **GPU-Accelerated Analytics** — Parallel reduction across millions of log entries using CUDA atomics
- **Real-World Log Parsing** — Parse Apache, HDFS, Syslog, and generic application logs from text files
- **Auto-Detection** — Automatically identifies log format from file content
- **Structure-of-Arrays Layout** — Optimized for coalesced GPU memory access (warp-aligned reads)
- **Dual Mode** — Synthetic benchmarking (10M logs) or real-world file parsing
- **Dataset Tooling** — Scripts to download Loghub datasets and generate realistic sample logs

## 📊 Performance

| Dataset | Records | Throughput | GPU Kernel |
|---------|---------|------------|------------|
| Synthetic | 10,000,000 | **383 M logs/sec** | 15.5 ms |
| Apache (100K) | 100,000 | 0.95 M logs/sec | 105 ms |
| Generic (100K) | 100,000 | **92.8 M logs/sec** | 0.77 ms |
| HDFS (2K) | 2,000 | 2.47 M logs/sec | 0.51 ms |

> Benchmarked on NVIDIA GPU with CUDA 13.3. Throughput includes H2D + kernel + D2H time.

## 🚀 Quick Start

### Prerequisites

- **NVIDIA GPU** with Compute Capability ≥ 6.0
- **CUDA Toolkit** ≥ 11.0
- **C++17** compatible compiler (MSVC, GCC, or Clang)
- **Python 3** (optional, for dataset scripts)

### Build

**Using nvcc directly (Windows/Linux):**
```bash
nvcc -O3 -std=c++17 --expt-relaxed-constexpr main.cu parser_kernel.cu log_generator.cpp log_parser.cpp -o log_analytics
```

**Using Make (Linux/WSL):**
```bash
make
```

**Using CMake:**
```bash
cmake -S . -B build
cmake --build build --config Release
```

### Run

```bash
# Synthetic benchmark mode (10M generated logs)
./log_analytics

# Parse a real log file (auto-detect format)
./log_analytics path/to/logfile.log

# Parse with explicit format
./log_analytics path/to/logfile.log apache
./log_analytics path/to/logfile.log hdfs
./log_analytics path/to/logfile.log syslog
./log_analytics path/to/logfile.log generic
```

## 📁 Project Structure

```
HYPE/
├── main.cu                 # Entry point — CLI, GPU pipeline orchestration
├── parser_kernel.cu        # CUDA analytics kernel (1 thread/log, atomicAdd)
├── parser_kernel.hpp       # Kernel declaration, AnalyticsResult struct, error macro
├── log_generator.cpp       # Synthetic log generation (CPU, weighted random)
├── log_generator.hpp       # LogSoA struct, LogLevel enum
├── log_parser.cpp          # Real-world log file parser (Apache/HDFS/Syslog/Generic)
├── log_parser.hpp          # Parser interface, LogFormat enum
├── CMakeLists.txt          # CMake build configuration
├── Makefile                # Make build (Linux/WSL)
├── generate_sample_logs.py # Generate realistic sample logs in multiple formats
├── datasets/
│   ├── README.md           # Dataset documentation & Loghub links
│   └── download_datasets.py# Download 2K sample datasets from Loghub
├── LICENSE
└── .gitignore
```

## 📂 Real-World Datasets

### Download from Loghub

```bash
# Download all 2K-line sample datasets
python datasets/download_datasets.py --all

# Download specific datasets
python datasets/download_datasets.py apache hdfs linux
```

Available datasets from [Loghub](https://github.com/logpai/loghub):

| Dataset | System | Lines | Format |
|---------|--------|-------|--------|
| Apache | Apache Web Server | ~48K | Error log |
| HDFS | Hadoop DFS | ~11M | Application log |
| Linux | Linux OS | ~25K | Syslog |
| Thunderbird | Supercomputer | ~11M | Syslog |
| BGL | BlueGene/L | ~4.7M | Supercomputer log |

### Generate Sample Logs

```bash
# Generate 1M Apache access logs
python generate_sample_logs.py --format apache --lines 1000000

# Generate HDFS logs with custom seed
python generate_sample_logs.py --format hdfs --lines 500000 --seed 123

# All supported formats: apache, hdfs, syslog, generic
```

## 🔧 How It Works

### Log Parsing (CPU)

The parser reads text log files line-by-line and extracts two fields per record:

| Format | Level Extraction | Response Time |
|--------|-----------------|---------------|
| **Apache** | HTTP status → 2xx/3xx=INFO, 4xx=WARN, 5xx=ERROR | Bytes sent |
| **HDFS** | Token-based (4th field: INFO/WARN/ERROR) | N/A (0.0) |
| **Syslog** | Keyword scan (error/warn/fail/crit) | N/A (0.0) |
| **Generic** | Bracketed tag: `[INFO]`, `[WARN]`, `[ERROR]` | `response_time=` field |

### GPU Analytics (CUDA Kernel)

```
For each log record (1 thread per log):
    1. Coalesced read of level[idx] and response_time[idx]
    2. atomicAdd(response_time_sum, rt)
    3. if level == ERROR: atomicAdd(error_count, 1)
    4. if level == WARN:  atomicAdd(warn_count, 1)
```

- **Block size**: 256 threads (8 warps)
- **Grid size**: ⌈N / 256⌉ blocks
- **Memory pattern**: SoA layout ensures coalesced reads within each warp
- **Requires**: Compute Capability ≥ 6.0 (for `float atomicAdd`)

## 📄 License

This project is licensed under the [MIT License](LICENSE).

## 🙏 Acknowledgments

- [Loghub](https://github.com/logpai/loghub) — Real-world log datasets for benchmarking
- [NVIDIA CUDA Toolkit](https://developer.nvidia.com/cuda-toolkit) — GPU computing platform
