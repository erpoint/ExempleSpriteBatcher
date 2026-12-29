# SPRITE BATCHER EXEMPLE

My implementation of the Sprite Batcher exemple from [SDL GPU Examples](https://github.com/TheSpydog/SDL_gpu_examples). A sprite batcher escencialy take a sprite from atlas and display it. More details at [moonside's website](https://moonside.games/posts/sdl-gpu-sprite-batcher/).

## Dependancy

* glslc
* libsdl3

## Compile

```SH
glslc -fshader-stage=vertex  ravioli.vert.hlsl -o ravioli.vert.spv
glslc -fshader-stage=fragment  ravioli.frag.hlsl -o ravioli.frag.spv
gcc -lSDL3 *.c -o spriteBatcherExample
```

## Run

```SH
./spriteBatcherExample
```

