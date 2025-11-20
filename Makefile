main: src/main.c src/perlin.h src/stb_image_write.h
	cc -O3 src/main.c -o main -I/usr/include/freetype2 -lfreetype -lm

output.gif: out/output-*.png
	ffmpeg -framerate 6 -i 'out/output-%d.png' output.gif -y
