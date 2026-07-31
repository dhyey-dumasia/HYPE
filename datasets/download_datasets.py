#!/usr/bin/env python3
"""
Script to download sample log datasets from Loghub.
These 2k line samples are useful for quick testing and development.
"""

import argparse
import os
import sys
import urllib.request
import urllib.error

DATASETS = {
    "apache": "https://raw.githubusercontent.com/logpai/loghub/master/Apache/Apache_2k.log",
    "hdfs": "https://raw.githubusercontent.com/logpai/loghub/master/HDFS/HDFS_2k.log",
    "linux": "https://raw.githubusercontent.com/logpai/loghub/master/Linux/Linux_2k.log",
    "thunderbird": "https://raw.githubusercontent.com/logpai/loghub/master/Thunderbird/Thunderbird_2k.log",
    "bgl": "https://raw.githubusercontent.com/logpai/loghub/master/BGL/BGL_2k.log"
}

def download_file(url, dest):
    """
    Downloads a file from a URL to a destination path and shows progress.
    """
    print(f"Downloading {url} to {dest}...")
    try:
        # We define a custom reporter for urlretrieve
        def reporthook(count, block_size, total_size):
            downloaded = count * block_size
            if total_size > 0:
                percent = int(downloaded * 100 / total_size)
                sys.stdout.write(f"\rProgress: {percent}% ({downloaded} / {total_size} bytes)")
            else:
                sys.stdout.write(f"\rDownloaded: {downloaded} bytes")
            sys.stdout.flush()

        urllib.request.urlretrieve(url, dest, reporthook=reporthook)
        print("\nDownload complete.\n")
    except urllib.error.URLError as e:
        print(f"\nNetwork error downloading {url}: {e.reason}", file=sys.stderr)
    except OSError as e:
        print(f"\nFile system error writing to {dest}: {e}", file=sys.stderr)
    except Exception as e:
        print(f"\nUnexpected error: {e}", file=sys.stderr)

def main():
    parser = argparse.ArgumentParser(description="Download 2k sample log datasets from Loghub.")
    parser.add_argument("--all", action="store_true", help="Download all available datasets.")
    parser.add_argument("--list", action="store_true", help="List available datasets.")
    parser.add_argument("datasets", nargs="*", help="Specific datasets to download by name.")
    
    args = parser.parse_args()

    if args.list:
        print("Available datasets:")
        for name in DATASETS:
            print(f"  - {name}")
        return

    to_download = []
    if args.all:
        to_download = list(DATASETS.keys())
    elif args.datasets:
        for ds in args.datasets:
            ds_lower = ds.lower()
            if ds_lower in DATASETS:
                to_download.append(ds_lower)
            else:
                print(f"Warning: Dataset '{ds}' not found. Use --list to see available options.")
    else:
        parser.print_help()
        return

    # Ensure output directory exists (the directory this script is in)
    output_dir = os.path.dirname(os.path.abspath(__file__))
    os.makedirs(output_dir, exist_ok=True)

    for ds in to_download:
        url = DATASETS[ds]
        filename = url.split("/")[-1]
        dest_path = os.path.join(output_dir, filename)
        print(f"Processing {ds} dataset...")
        download_file(url, dest_path)

if __name__ == "__main__":
    main()
