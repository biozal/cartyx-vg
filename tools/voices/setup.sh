#!/bin/sh
# Run from a dedicated worktree on Apple Silicon.
set -eu
cd "$(dirname "$0")/../.."
export HF_HOME="$PWD/.audition/hf"
if [ ! -x .audition/venv/bin/python ]; then
    uv venv --python 3.12 .audition/venv
fi
uv pip install --python .audition/venv/bin/python mlx-audio==0.6.13 soundfile==0.14.0 transformers==5.27.1 mlx==0.33.0
fetch_model() {
    .audition/venv/bin/hf download "mlx-community/$1" --revision "$2" \
        --exclude '*.wav' --local-dir ".audition/$1"
}
fetch_model VoxCPM2-bf16 a7fb80d9056983135a54ca3f71fcc5a637ccddf5
fetch_model Qwen3-TTS-12Hz-1.7B-Base-bf16 a6eb4f68e4b056f1215157bb696209bc82a6db48
fetch_model Qwen3-TTS-12Hz-1.7B-VoiceDesign-bf16 7d3824abff87e49756bb0f83fb5411de75d160c4
