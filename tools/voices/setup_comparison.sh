#!/bin/sh
# Run setup.sh first. The three additional engines use the worktree's model cache.
set -eu
cd "$(dirname "$0")/../.."
export HF_HOME="$PWD/.audition/hf"
fetch_checkpoint() {
    .audition/venv/bin/hf download "$1" --revision "$2" --exclude '*.py' --exclude 'images/*'
    # MLX resolves auxiliary tokenizers through the cache's main ref offline.
    repo="$HF_HOME/hub/models--$(printf '%s' "$1" | sed 's|/|--|g')"
    if [ ! -e "$repo/refs/main" ]; then
        mkdir -p "$repo/refs"
        printf '%s' "$2" > "$repo/refs/main"
    elif [ "$(cat "$repo/refs/main")" != "$2" ]; then
        echo "Different cached revision for $1 in $repo" >&2
        exit 1
    fi
}
fetch_checkpoint mlx-community/ZONOS3-Mini c3b1320037be83fdbe57586bd6678573de1789f4
fetch_checkpoint mlx-community/S3TokenizerV2 e0c9886f0e1c35ae85b1f27277416fb19fc72bec
fetch_checkpoint mlx-community/chatterbox-multilingual-v3 03565773edd72e949572557597af8063bb49a18a
fetch_checkpoint OpenMOSS-Team/MOSS-Audio-Tokenizer 3cd226ba2947efa357ef453bcad111b6eafba782
fetch_checkpoint OpenMOSS-Team/MOSS-TTS-v1.5 e67c3af90c539c7cd018ea9d11563b93126a5423
