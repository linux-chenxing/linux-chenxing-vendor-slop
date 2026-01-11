from __future__ import print_function
from sys import argv
import sys
import os
import argparse
import json
from shutil import copyfile

def padmux_check(dts_name, pinmux_name):

    if os.path.exists(dts_name):
        dtsi_file = open(dts_name, 'r')
    else:
        print("Dtb {} not exists".format(dts_name))
        return 1
    padmux = 0
    dtsi_read = dtsi_file.readline()
    while dtsi_read:
        if dtsi_read.find('sstar,padmux') != -1:
            dtsi_read = dtsi_file.readline()
            while dtsi_read.find('};') == -1:
                if dtsi_read.find('schematic') != -1:
                    padmux = dtsi_read
                    break
                else:
                    dtsi_read = dtsi_file.readline()
        else:
            dtsi_read = dtsi_file.readline()
    if not padmux:
        return 1
    padmux = padmux[padmux.find('<') + 1:padmux.find('>')]
    padmux = padmux.split(' ')
    pad_digit = [0 for i in range(int(len(padmux)/3))]
    pad_mode = [0 for i in range(int(len(padmux)/3))]
    mdrv_puse = [0 for i in range(int(len(padmux)/3))]

    pinmux_file = open(pinmux_name, 'r')
    pinmux_read = pinmux_file.readlines()
    pinmux_pad = [0 for i in range(len(pinmux_read))]
    pinmux_mode = [0 for i in range(len(pinmux_read))]
    pinmux_num = 0
    line_num = 0

    while line_num < len(pinmux_read):
        while pinmux_read[line_num].find('const ST_PadMuxInfo') != -1:
            line_num = line_num + 1
            while '{' in pinmux_read[line_num]:
                if '},' in pinmux_read[line_num]:
                    mux_info = pinmux_read[line_num]
                else:
                    mux_info = pinmux_read[line_num].replace('\n', '')
                    line_num = line_num + 1
                    if '}' in pinmux_read[line_num]:
                        mux_info = mux_info + pinmux_read[line_num].lstrip()

                mux_info = mux_info.replace('{', '').replace('},', '')
                mux_info = mux_info.split(',')
                pinmux_pad[pinmux_num] = int(mux_info[0].strip(), 10)
                pinmux_mode[pinmux_num] = int(mux_info[5].strip(), 16)
                pinmux_num += 1
                line_num += 1

        line_num = line_num + 1

    for num in range(len(pad_digit)):
        pad_digit[num] = int(padmux[num * 3], 16)
        pad_mode[num] = int(padmux[1 + num * 3], 16)
        mdrv_puse[num] = int(padmux[2 + num * 3], 16)

    for check_num in range(len(pad_digit)):
        compared_num = check_num + 1
        while compared_num < (len(pad_digit)):
            if pad_digit[check_num] != pad_digit[compared_num]:
                compared_num = compared_num + 1
            else:
                print(
                    '[\033[0;31;40mpadmux setting error\033[0m] Please confirm whether the PAD with the PAD INDEX: '
                    '\033[0;31;40m{}\033[0m is reused !'.format(pad_digit[check_num]))
                exit(-1)

    for check_num in range(len(mdrv_puse)):
        compared_num = check_num + 1
        while compared_num < (len(mdrv_puse)):
            if mdrv_puse[check_num] != mdrv_puse[compared_num]:
                compared_num = compared_num + 1
            else:
                print(
                    '[\033[0;31;40mpadmux setting error\033[0m] Please confirm whether the PUSE with the PAD INDEX: '
                    '\033[0;31;40m{}\033[0m is reused !'.format(pad_digit[check_num]))
                exit(-1)

    for check_num in range(len(pad_digit)):
        flag = 0
        if pad_digit[check_num] > max(pinmux_pad):
            check_num += 1
            continue
        for pin_compared_num in range(len(pinmux_pad)):
            if pad_digit[check_num] == pinmux_pad[pin_compared_num]:
                if pad_mode[check_num] == pinmux_mode[pin_compared_num]:
                    flag = 1
            if pin_compared_num == len(pinmux_pad) - 1 and flag != 1:
                print(
                    '[\033[0;31;40mpadmux setting error\033[0m] Please confirm whether the \033[0;31;40mPAD\033[0m and'
                    '\033[0;31;40m MODE\033[0m match. The unmatch occurred in PAD INDEX: \033[0;31;40m{}\033[0m'
                    .format(pad_digit[check_num]))
                exit(-1)

    for check_num in range(len(pad_digit)):
        flag = 0
        if pad_mode[check_num] == 0:
            continue
        for pin_compared_num in range(len(pinmux_pad)):
            if pad_mode[check_num] == pinmux_mode[pin_compared_num]:
                if pinmux_pad[pin_compared_num] not in pad_digit:
                    print(
                        '[\033[0;31;40mpadmux setting error\033[0m] Please write all the Pads corresponding to one'
                        ' ModeVal! the gpio index is: \033[0;31;40m{}\033[0m'.format(pad_digit[check_num]))
                    exit(-1)
                else:
                    for Dtsi_Compared_Line in range(len(pad_digit)):
                        if pad_digit[Dtsi_Compared_Line] == pinmux_pad[pin_compared_num]:
                            if pad_mode[Dtsi_Compared_Line] != pinmux_mode[pin_compared_num]:
                                if pad_mode[Dtsi_Compared_Line] != 0:
                                    flag = 1
                        if flag == 1:
                            print(
                                '[\033[0;31;40mpadmux setting error\033[0m] Please write all the Pads corresponding '
                                'to one ModeVal! the gpio index is: \033[0;31;40m{}\033[0m'.format(pad_digit[check_num])
                                 )
                            exit(-1)

    print('The configuration of GPIO & PADMUX is \033[0;32;40mcorrect\033[0m!')


def parse_args():
    parser = argparse.ArgumentParser(description='SigmaStar padmux setting check tool')
    parser.add_argument("-m", '--mode', help="type of dtb", required=True)
    parser.add_argument("-c", '--config', help="specify config file")
    parser.add_argument("-o", '--out', help="dtbo output path")
    parser.add_argument("-p", '--compile', help="CROSS_COMPILE")
    parser.add_argument("-n", '--chip_name', help="chip_name", required=True)
    parser.add_argument("-d", '--dtb', help="dtb file")
    args = parser.parse_args()

    return args

def main():
    global SRC_TREE
    global OBJ_TREE

    args = parse_args()

    if os.getenv('objtree'):
        OBJ_TREE = os.path.abspath(os.getenv('objtree'))
    else:
        OBJ_TREE = os.path.abspath(".")

    if os.getenv('srctree'):
        SRC_TREE = os.path.abspath(os.getenv('srctree'))
    else:
        SRC_TREE = os.path.abspath(".")

    chip_name = args.chip_name
    pinmux_source_path = os.path.join(SRC_TREE, "drivers/sstar/gpio/{}/mhal_pinmux.c".format(chip_name))
    if not os.path.exists(pinmux_source_path):
        print("pinmux source {} not exists".format(pinmux_source_path))
        return 1

    pinmux_tmp_path = os.path.join(SRC_TREE, "drivers/sstar/gpio/{}/tmp_pinmux.c".format(chip_name))
    pinmux_tmp_file = open(pinmux_tmp_path, "wb")
    copyfile(pinmux_source_path, pinmux_tmp_path)
    pinmux_tmp_file.close()

    with open(pinmux_tmp_path, 'r') as r:
        lines = r.readlines()
    with open(pinmux_tmp_path, 'w') as w:
        for line in lines:
            if 'include "ms_platform.h"' not in line:
                w.write(line)

    tmp_table_path = os.path.join(SRC_TREE, "tmp_pinmux_table")
    dtx_diff_path = os.path.join(SRC_TREE, "scripts/dtc/dtx_diff")
    tmp_decomp_dts_path = os.path.join(SRC_TREE, "tmp_decomp_dts")
    os.system("cpp -w -undef  -x assembler-with-cpp -I{} -I{} -I{} {} > {}".format(
              os.path.join(SRC_TREE, "include"),
              os.path.join(SRC_TREE, "drivers/sstar/include"),
              os.path.join(SRC_TREE, "drivers/sstar/include/{}".format(chip_name)),
              pinmux_tmp_path,
              tmp_table_path))

    if args.mode == 'dtbo':
        with open(args.config) as config_file_handle:
            configs = json.load(config_file_handle)
        if ("entries" not in configs) or (not len(configs["entries"])):
            print("Not entries at config file: {}\nexit...".format(args.config))
            exit(1)
        for entry_name in configs["entries"]:
            if "source" not in configs["entries"][entry_name]:
                print("Not 'source' at entry: {}\nexit...".format(configs["entries"][entry_name]))
                exit(1)
            dts_path_prop = configs["entries"][entry_name]["source"]
            dts_dir = os.path.dirname(dts_path_prop)
            dts_name, suffix = os.path.splitext(os.path.basename(dts_path_prop))
            dtbo_path = os.path.join(OBJ_TREE, dts_dir, "{}.dtbo".format(dts_name))
            os.system("{dtx_diff} {dtbo} > {dts}".format(
                      dtx_diff=dtx_diff_path,
                      dtbo=dtbo_path,
                      dts=tmp_decomp_dts_path))

            print("[\033[0;34;40m{dts}.dtbo\033[0m]:".format(dts=dts_name), end="")
            ret = padmux_check(tmp_decomp_dts_path, tmp_table_path)
            if ret == 1:
                print("The configuration of GPIO&PADMUX is not included in this file")
            os.remove("{dts}".format(dts=tmp_decomp_dts_path))

    elif args.mode == 'dtb':
        dtb_name = args.dtb
        dtbo_path = os.path.join(SRC_TREE, "{}".format(dtb_name))
        os.system("{dtx_diff} {dtb} > {dts}".format(dtx_diff=dtx_diff_path, dtb=dtbo_path, dts=tmp_decomp_dts_path))
        ret = padmux_check(tmp_decomp_dts_path, tmp_table_path)
        if ret == 1:
            exit(0)
        os.remove("{dts}".format(dts=tmp_decomp_dts_path))

    else:
        print('\033[0;31;40mPlease input a valid mode\033[0m')
        exit(-1)

    os.remove("{table}".format(table=tmp_table_path))
    os.remove("{table}".format(table=pinmux_tmp_path))

if __name__ == "__main__":
    main()
