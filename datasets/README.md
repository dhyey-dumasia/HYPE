# Real-World Log Datasets for HYPE

This directory contains resources for acquiring and working with real-world log datasets for testing and using HYPE.

## Recommended Datasets (Loghub)

We recommend using datasets from [Loghub](https://github.com/logpai/loghub). The following table lists some of the most commonly used datasets:

| Dataset | Source System | Approx Lines | Size | Log Format | Zenodo Link |
|---------|--------------|-------------|------|------------|-------------|
| Apache | Apache Web Server | ~48K | 4.9 MB | Access log (Combined format) | https://zenodo.org/records/8275861 |
| HDFS | Hadoop DFS | ~11M | 1.5 GB | Application log | https://zenodo.org/records/8275861 |
| Linux | Linux OS | ~25K | 2.3 MB | Syslog | https://zenodo.org/records/8275861 |
| Thunderbird | Supercomputer | ~11M | 1.6 GB | Syslog (supercomputer) | https://zenodo.org/records/8275861 |
| BGL | BlueGene/L | ~4.7M | 725 MB | Supercomputer log | https://zenodo.org/records/8275861 |

## How to Download

You can manually download the full datasets from the Zenodo links provided in the table above. 

Alternatively, for quick testing, you can use the included Python script to download the 2K line sample datasets directly from the Loghub repository:

```bash
python download_datasets.py --all
```

To list available datasets:
```bash
python download_datasets.py --list
```

## How to Use with HYPE

Once you have downloaded or generated log files, you can process them using HYPE's log analytics tool:

```bash
log_analytics <file> [format]
```

### Supported Formats
- `apache`: Apache Access logs
- `hdfs`: Hadoop Distributed File System logs
- `syslog`: Standard Linux/Unix syslogs
- `generic`: Generic timestamped logs
- `auto`: Automatic format detection

## Sample Log Generator

If you don't want to download external datasets, you can generate realistic mock logs locally using the included generator script at the project root:

```bash
python ../generate_sample_logs.py --format apache --lines 100000 --output datasets/sample_apache.log
```
Supported formats for generation: `apache`, `hdfs`, `syslog`, `generic`.

## License and Citations

The datasets provided by Loghub are subject to their respective licenses. Please refer to the [Loghub GitHub Repository](https://github.com/logpai/loghub) for detailed information on licensing and citation requirements when using these datasets in academic or commercial projects.
