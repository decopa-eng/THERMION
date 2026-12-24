#!/usr/bin/env bash
# Original host-only archive ordering witness. Relocatable outputs only.
set -euo pipefail
mkdir -p /tmp/r040-local
cd /tmp/r040-local
cat > a.c <<'EOF'
extern int b(void); extern int ext(void); extern int shared(void); extern int optional(void) __attribute__((weak)); extern int sibling(void); int root(void){return b()+ext()+shared()+sibling()+(optional?optional():0);}
EOF
cat > sibling.c <<'EOF'
int sibling(void){return 3;}
EOF
cat > b.c <<'EOF'
extern int c(void); int b(void){return c();} __attribute__((weak)) int shared(void){return 1;}
EOF
cat > c.c <<'EOF'
int c(void){return 2;} int shared(void){return 4;} int optional(void){return 5;}
EOF
for f in a sibling b c; do gcc -ffunction-sections -fno-pic -fno-pie -c "$f.c" -o "$f.o"; done
ar rcs liba.a a.o sibling.o
ar rcs libb.a b.o
ar rcs libcfixture.a c.o
readelf -Ws liba.a
ld -r -u root -o ordered.o liba.a libb.a libcfixture.a
ld -r -u root -o reversed.o libcfixture.a libb.a liba.a
ld -r -u root -o grouped.o --start-group libcfixture.a libb.a liba.a --end-group
for f in ordered reversed grouped; do echo "$f"; nm -g "$f.o"; readelf -h "$f.o" | grep -E 'Type:|Entry point|program headers:'; done
sha256sum *.o *.a
gcc --version | head -1
ld --version | head -1
