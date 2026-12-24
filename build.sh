#!/usr/bin/bash
# gcc -O3 -Wall -o app main.c -lvulkan -lglfw -lm -lstbimage
if [[ $# -lt 1 ]]; then
    echo "Please declare d | r for build mode"
    exit 1
fi

./compileShaders.sh

if [[ "$1" == "r" ]]; then
    gcc -Wall -O3 -o app main.c camera.c vulkanApp.c  -lvulkan -lglfw -lm -lstbimage
    echo "Built release"
fi

if [[ "$1" == "d" ]]; then
    gcc -fsanitize=address -Wall -g -o app main.c vulkanApp.c camera.c perlin/perlin.c -lvulkan -lglfw -lm -lstbimage
    echo "Built debug"
fi

