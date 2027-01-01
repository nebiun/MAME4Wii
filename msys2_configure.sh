#!/bin/bash

#--------------------------------
# Installa i pacchetti necessari
#--------------------------------
lista="mingw-w64-cross-mingw64-gcc"
for pkg in ${lista}
do
	pacman -Qi "$pkg" &> /dev/null
	if [[ $? -ne 0 ]]
	then
		echo -e "Installing ${pkg}..."
		pacman -Sy "${pkg}"
		if [[ $? -ne 0 ]]
		then
			echo "error."
			exit 1
		fi
		echo "done."
	fi
done

#--------------------------------------------------
# Installa i pacchetti necessari a mingw-w64-cross
#--------------------------------------------------
mkdir -p /tmp/mingw_pkgs && cd /tmp/mingw_pkgs

# Recupera automaticamente i nomi esatti dei pacchetti più recenti
REPO_URL="https://repo.msys2.org/mingw/mingw64"
ZLIB_PKG=$(curl -s "$REPO_URL/" | grep -oE 'mingw-w64-x86_64-zlib-[0-9][^"]+\.pkg\.tar\.zst' | grep -v '\.sig' | tail -n 1)
LIBPNG_PKG=$(curl -s "$REPO_URL/" | grep -oE 'mingw-w64-x86_64-libpng-[0-9][^"]+\.pkg\.tar\.zst' | grep -v '\.sig' | tail -n 1)

# 3. Scarica entrambi gli archivi con curl (-L segue i redirect del mirror, -O mantiene il nome file)
curl -LO "$REPO_URL/$ZLIB_PKG"
curl -LO "$REPO_URL/$LIBPNG_PKG"

# 4. Estrai e copia i file nel sysroot del cross-compilatore
tar --use-compress-program=unzstd -xf "$ZLIB_PKG"
tar --use-compress-program=unzstd -xf "$LIBPNG_PKG"

cp -r mingw64/include/* /opt/x86_64-w64-mingw32/include/
cp -r mingw64/lib/* /opt/x86_64-w64-mingw32/lib/
cp -r mingw64/bin/*.dll /opt/x86_64-w64-mingw32/bin/

# 5. Pulisci i file temporanei
cd ~ && rm -rf /tmp/mingw_pkgs
exit 0
