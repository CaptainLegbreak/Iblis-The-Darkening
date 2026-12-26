pgrep -x Xvfb >/dev/null || { rm -f /tmp/.X78-lock; setsid Xvfb :78 -screen 0 1280x1024x24 >/dev/null 2>&1 & sleep 2; }
