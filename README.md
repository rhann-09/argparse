# argparse

C++20 static library for parsing command line arguments, similar to Python's argparse.

```sh
make                                                                      # builds libargparse.a
g++ -std=c++20 -Iinclude examples/main.cpp libargparse.a -o example      # build example
./example -name=alice -count=3 -scale=1e-3 -dry-run                       # run example
./example -h                                                              # print the help (or -help)
```
