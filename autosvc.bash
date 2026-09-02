#!/usr/bin/env bash

# 使用README中查找到的 /dev/input/by-id/ 路径替换 $(Device)

evsend=$(cat <<EOF
[Unit]
Description=Forward keyboard events to a virtual device.
After=graphical.target
BindsTo=graphical.target
Wants=graphical.target

[Service]
User=root
Group=root
Type=simple
ExecStart=$(pwd)/out/evsend -input $(Device)
Restart=always
RestartSec=5
KillMode=mixed
TimeoutStopSec=10

[Install]
WantedBy=graphical.target

EOF
)

volume=$(cat <<EOF
[Unit]
Description=Forward keyboard events to a virtual device.
After=graphical.target
BindsTo=graphical.target
Wants=graphical.target

[Service]
User=root
Group=root
Type=simple
ExecStart=$(pwd)/out/volume -input $(Device)
Restart=always
RestartSec=5
KillMode=mixed
TimeoutStopSec=10

[Install]
WantedBy=graphical.target

EOF
)

echo "$evsend" > evsend.service
echo "$volume" > volume.service

