#!/usr/bin/env bash
# Downloads the PPHumanSeg person-segmentation model used by milestone 3.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
model_dir="$repo_root/models"
model_name="human_segmentation_pphumanseg_2023mar.onnx"
url="https://github.com/opencv/opencv_zoo/raw/main/models/human_segmentation_pphumanseg/$model_name"

mkdir -p "$model_dir"

if [[ -s "$model_dir/$model_name" ]]; then
  echo "Already present: $model_dir/$model_name"
  exit 0
fi

echo "Downloading $model_name ..."
curl -sSL -o "$model_dir/$model_name" "$url"
echo "Saved to $model_dir/$model_name"
