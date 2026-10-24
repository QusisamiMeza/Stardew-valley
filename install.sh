#!/bin/bash
set -e

sudo apt update
sudo apt install -y build-essential cmake git \
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev \
    qt6-base-devQt6::Widgets