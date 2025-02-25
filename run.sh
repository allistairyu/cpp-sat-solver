#!/bin/bash

########################################
############# CSCI 2951-O ##############
########################################
E_BADARGS=65
if [ $# -ne 1 ]
then
	echo "Usage: `basename $0` <input>"
	exit $E_BADARGS
fi

if [ ! -f build/bin/sat_solver ]; then
    echo "Error: Binary not found. Run ./compile.sh first."
    exit 1
fi
	
#input=$1

./build/bin/sat_solver "$1"
