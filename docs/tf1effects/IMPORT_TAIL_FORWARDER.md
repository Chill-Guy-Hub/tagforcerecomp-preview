# Import tail forwarder

One complete function from the exact-ID inventory: `09F620A4` (offset `F68A4`, 8 bytes) is a tail jump to the module's import
stub `09F671B8`, which resolves to the libehsys NID `1460C6FD` (`ehsys::nid::GetNetworkScene` in `ehsys.h`, where the name is
marked a guess). The replacement `ForwardToImport1460C6FD` keeps a neutral name for that reason and calls the import with
`callNidKeepRegs`, so the argument registers and the import's result are the caller's own; nothing is rewritten.

## Reproduction and bounded evidence

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -fPIC -shared -Idecomp -Iruntime/core \
  tools/test/tf1effects/import_tail_forwarder/native_driver.cpp decomp/libduel_eng/import_tail_forwarder.cpp -o /tmp/import_tail_forwarder.so
python3 tools/test/tf1effects/import_tail_forwarder/native_differential.py --prx /private/local/libduel_eng.prx --library /tmp/import_tail_forwarder.so
```

Oracle: EU PRX SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; the original two instructions run
under Unicorn with random registers at two module bases (4,096 comparisons). The test driver supplies a controlled double
for `callNidKeepRegs` that reports the import to the oracle as a boundary at its stub offset; registers (including HI/LO)
and memory are compared there and at exit. This proves the forwarding contract only, not what the import does. The run was
repeated with undefined-behavior trap instrumentation and a deliberate argument change was detected.
