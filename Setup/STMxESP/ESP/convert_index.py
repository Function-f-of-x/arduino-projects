import os

print("Converting index.html to raw c++ string...")

with open('src/index.html', 'r') as source, open('include/index.h', 'w') as destination:
  destination.write(f'#ifndef INDEX_H\n#define INDEX_H\n\nconst char* mainPage PROGMEM = R"htmldata(\n{source.read()}\n)htmldata";\n#endif')

print("Success!")
