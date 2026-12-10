; The demo reel: every effect in a row. The last one ends in the dark by itself.

        .import mandelbrot, plasma, solid, stars, life, fire
        .export playlist

        .rodata
playlist:
        .word mandelbrot, plasma, solid, stars, life, fire, 0
