# rec.sh SECONDS [FILE]: films the game window at 25 frames a second
mkdir -p /tmp/gl
DISPLAY=:78 ffmpeg -y -loglevel error -f x11grab -framerate 25 -video_size 800x600 -draw_mouse 0 -i :78+240,225 -t $1 -c:v libx264 -qp 0 -preset ultrafast ${2:-/tmp/gl/v.mkv}
