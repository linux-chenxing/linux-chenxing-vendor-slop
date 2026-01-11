#!/bin/sh
base_path=$(dirname $(readlink -f "$0"))

echo "######control in/out count=1024, vary=1 max_size=1024#####"
$base_path/testusb -a -t14 -v1 -c1024 -s1024
if [ $? != 0 ]; then
    echo "control in/out test fail-------->fail !!!"
    exit 1
fi

echo
echo "#####iso out count=3072, vary=1, max_size=3072#####"
$base_path/testusb -a -t15  -c3072  -s3072  -g1 -v1
if [ $? != 0 ]; then
    echo "iso out test fail-------->fail !!!"
    exit 1
fi

echo
echo "#####iso in count=3072, vary=1, max_size=3072#####"
$base_path/testusb -a -t16  -c3072  -s3072  -g1 -v1
if [ $? != 0 ]; then
    echo "iso in test fail-------->fail !!!"
    exit 1
fi

echo
echo "#####bulk out count=30720, vary=1, max_size=30720#####"
$base_path/testusb -a -t3  -c30720  -s30720  -g1 -v1
if [ $? != 0 ]; then
    echo "bulk out test fail-------->fail !!!"
    exit 1
fi

echo
echo "#####bulk in count=30720, vary=1, max_size=30720#####"
$base_path/testusb -a -t4  -c30720  -s30720  -g1 -v1
if [ $? != 0 ]; then
    echo "bulk in test fail-------->fail !!!"
    exit 1
fi

echo
echo "#####interrupt out count=64, vary=1, max_size=64#####"
$base_path/testusb -a -t25  -c64  -s64 -v1
if [ $? != 0 ]; then
    echo "interrupt out test fail-------->fail !!!"
    exit 1
fi

echo
echo "#####interrupt in count=64, vary=1, max_size=64#####"
$base_path/testusb -a -t26  -c64  -s64 -v1
if [ $? != 0 ]; then
    echo "interrupt in test fail-------->fail !!!"
    exit 1
fi

exit 0



