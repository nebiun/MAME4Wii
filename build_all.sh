#!/bin/bash
# SETA and TAITO_SEIBU must be kept together because they share drivers.

size=/c/devkitPro/devkitPPC/bin/powerpc-eabi-size.exe
prj=powerpc-eabi-mame4wii
obj=obj/wii/${prj}
hbc_src="src/hbc"
hbc_home="HBC"
hbc_appname="mame4wii"
hbc_apps="${hbc_home}/apps/${hbc_appname}"
hbc_mame="${hbc_home}/${hbc_appname}/"
hbc_mamelibs="${hbc_mame}/libs"
hbc_mamesnap="${hbc_mame}/snap"
hbc_mamecrash="${hbc_mame}/crash"
hbc_mamelogs="${hbc_mame}/logs"
hbc_mameroms="${hbc_mame}/roms"
hbc_mameother="${hbc_mame}/cfg ${hbc_mame}/nvram"
m4w_version="1.36.1"
elf_home="ELF"
cwd=$(pwd)

if [[ "$1" == "--osd" ]]
then
	rm -fr ${obj}/libosd.a ${obj}/osd
	shift
fi

if [[ "$1" == "--force" ]]
then
	rm -fr ${obj}
	shift
fi

# Build native tools
echo "Building native tools"
mkdir -p tools

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
		real_gcc="/opt/bin/x86_64-w64-mingw32-gcc.exe"
        exe=".exe"
        ;;
    *)
		real_gcc="gcc"
        exe=""
        ;;
esac

"${real_gcc}" -O2 -o "tools/file2str${exe}" -static  src/build/file2str.c || exit 1
"${real_gcc}" -O2 -o "tools/png2bdc${exe}"  -static  src/build/png2bdc.c -lpng -lz -lm || exit 1
"${real_gcc}" -O2 -o "tools/m68kmake${exe}" -static  src/emu/cpu/m68000/m68kmake.c || exit 1
"${real_gcc}" -O2 -o "tools/tmsmake${exe}"  -static -Isrc/osd src/emu/cpu/tms57002/tmsmake.c || exit 1

# Library 
echo "Make Mame4Wii library"
cd src/libMame4Wii
make uninstall >& /dev/null
make clean
make
if [[ $? -eq 0 ]]
then
	make install
fi
cd ${cwd}

mkdir -p ${hbc_home} ${elf_home}

if [[ "${1}" == "" ]]
then
	source ./liste.env
	lista_totale="${lista_taito} ${lista_sega} ${lista_konami} ${lista_neogeo}"

	mkdir -p ${hbc_mamelibs}

	rm -f ${hbc_mamelibs}/*
	rm -f ${elf_home}/*

	echo "Make LIBS"
	rm -f ${obj}/version.o
	for ll in ${lista_totale}
	do
		build="MAME4Wii${ll}"
		lista="${ll}"

		make_par=""
		for l in ${lista}; do
			if [[ ${l:0:1} == "#" ]]; then
				echo "skip ${l:1}"
			else
				make_par="${make_par} -D${l}"
			fi
		done
		rm -f ${obj}/mame/4wii.o ${build}.elf ${build}.dol

		make GAME_LIST="${make_par}" WII_VERSION="${m4w_version}" WII_BUILD="${build}"
		if [[ $? -eq 0 ]]
		then
			mkdir -p ${elf_home}
			mv ${prj}.elf ${build}.elf
			mv ${prj}.dol ${hbc_mamelibs}/${build}.dol
			$size  ${build}.elf
			mv -f ${build}.elf ${elf_home}/.
		else
			echo "Failed make ${build}"
			exit 1
		fi
	done
fi

# MENU
echo "Make MENU"
mkdir -p ${hbc_apps}
rm -f ${hbc_apps}/*
cd src/menu
make clean
make
if [[ $? -eq 0 ]]
then
	cp -f menu.dol ${cwd}/${hbc_apps}/boot.dol
else
	echo "Failed make menu"
	exit 1
fi
cd ${cwd}

if [[ "${1}" == "" ]] || [[ "${1}" == "hbc" ]]
then
	# Make homebrew app
	echo "Make homebrew app"
	now=$(date +%Y%m%d)

	echo '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'  > ${hbc_apps}/meta.xml
	echo '<app version="'${m4w_version}'">'							>> ${hbc_apps}/meta.xml
	echo "	<name>${hbc_appname}</name>"							    >> ${hbc_apps}/meta.xml
	echo '	<coder>Nebiun</coder>'									>> ${hbc_apps}/meta.xml
	echo '	<version>'${m4w_version}'(MAME 0.136s)</version>'		>> ${hbc_apps}/meta.xml
	echo '	<release_date>'${now}'</release_date>'					>> ${hbc_apps}/meta.xml
	echo '	<short_description>Arcade Emulation</short_description>'>> ${hbc_apps}/meta.xml
	echo '	<long_description>MAME for Wii based on WII Mame 1.0</long_description>'>> ${hbc_apps}/meta.xml
	echo '	<no_ios_reload/>'										>> ${hbc_apps}/meta.xml
	echo '</app>'													>> ${hbc_apps}/meta.xml

	# IMAGE & INI
	cp -f "${hbc_src}/${hbc_appname}.png" "${hbc_apps}/icon.png"
	cp -f "${hbc_src}/mame.ini" "${hbc_mame}/."

	# DIRECTORIES
	mkdir -p ${hbc_mamesnap}
	mkdir -p ${hbc_mamelogs}
	mkdir -p ${hbc_mamecrash}
	mkdir -p ${hbc_mameroms}
	for f in ${hbc_mameother}
	do
		mkdir -p "${f}"
	done

	# SNAPSHOT
	rm -f ${hbc_mamesnap}/*
	cp -f ${hbc_src}/nosnap.png ${hbc_mamesnap}/.
	if [[ -d mame4wii_snap ]]
	then
		cp -f mame4wii_snap/* ${hbc_mamesnap}/.
	fi
	cd ${hbc_mamesnap}
	rm -f "${cwd}/${hbc_home}/${hbc_appname}_snap.zip"
	zip -r "${cwd}/${hbc_home}/${hbc_appname}_snap.zip" *.png
	cd ${cwd}
	
	# BUILD APP ARCHIVE
	cd ${hbc_home}
	rm -f ${hbc_appname}-*.zip
	zip -r "${hbc_appname}-${m4w_version}.zip" apps mame4wii
	cd ${cwd}

fi
exit 0
