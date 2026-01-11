#!/usr/bin/python3
#
# Copyright (c) [2019~2020] SigmaStar Technology.
#
#
# This software is licensed under the terms of the GNU General Public
# License version 2, as published by the Free Software Foundation, and
# may be copied, distributed, and modified under those terms.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License version 2 for more details.
#

import sys
import os
import argparse
import errno
import json
import time
import subprocess
import platform
import pathlib

enable_tracing_log = False
SCRIPT_PATH = os.path.abspath(os.path.dirname(__file__))
DTC_PATH = ""
MKDTIMG_PATH = ""
SRC_TREE = ""
OBJ_TREE = ""

def exec_cmd(command, timeout=300):
    if enable_tracing_log:
        print("exec command:", command)

    start_time = time.time()

    subp = subprocess.Popen(command,shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    while subp.poll() is None:
        if enable_tracing_log:
            print(subp.communicate()[0].decode(), end="")
        if time.time() - start_time > timeout:
            print("timedout {} seconds expried while execute command:{} killing...".format(timeout, command))
            subp.kill()
            raise TimeoutError()

    if subp.returncode != 0:
        print("command:'{}' fail.\nErr code:{}\n".format(command, subp.returncode))
        raise ChildProcessError()

def make_dtbo_image(configs, args):
    command = "{} {} {} ".format(
            MKDTIMG_PATH,
            "create",
            os.path.join(args.out, "dtbo.img"))

    if ("global_options" in configs) and (len(configs["global_options"])):
        for opt_key in configs["global_options"]:
            command = command + "--{}={} ".format( opt_key, configs["global_options"][opt_key])

    for entry_name in configs["entries"]:
        # get 'dtbo' prop which fill by function 'collect_all_dtbo', append dtbo path to command
        command = command + configs["entries"][entry_name]["dtbo"] + " "

        # get 'options' prop, append extenal options for current dtbo entry to command
        if ("options" in configs["entries"][entry_name]) and (len(configs["entries"][entry_name]["options"])):
            for opt_key in configs["entries"][entry_name]["options"]:
                command = command + "--{}={} ".format(opt_key, configs["entries"][entry_name]["options"][opt_key])

    print("Building: {} ...".format(os.path.join(args.out, "dtbo.img")))
    exec_cmd(command)

def build_dtbo(dts_path, preprocessing_dts):
    cpp_base_args = "-nostdinc -undef -D__DTS__ -x assembler-with-cpp -I{} -I{} -I{} -I{}".format(
        os.path.join(SRC_TREE, "scripts/dtc/include-prefixes"),
        os.path.join(SRC_TREE, "include"),
        os.path.join(OBJ_TREE, "include"),
        os.path.join(SRC_TREE, "drivers/sstar/include"))

    # dts_path: dtbo/pioneer5-ssc028a-s01a-padmux.dts (from json dts prop setting)
    # dts_dir: dtbo
    # dts_abs_path: $(SRC_TREE)/dtbo/pioneer5-ssc028a-s01a-padmux.dts
    # dts_name: pioneer5-ssc028a-s01a-padmux suffix: dts
    # decomp_dts_path: $(OBJ_TREE)/$(dts_dir)/.$(dts_name).dts.d
    # temp_dts_path: $(OBJ_TREE)/$(dts_dir)/.$(dts_name).dts.tmp
    # dtbo_path: $(OBJ_TREE)/$(dts_dir)/$(dts_name).dtbo
    dts_dir = os.path.dirname(dts_path)
    dts_abs_path = os.path.join(SRC_TREE, dts_path)
    dts_name, suffix = os.path.splitext(os.path.basename(dts_path))
    decomp_dts_path = os.path.join(OBJ_TREE, dts_dir, ".{}.dts.d".format(dts_name))
    temp_dts_path = os.path.join(OBJ_TREE, dts_dir, ".{}.dts.tmp".format(dts_name))
    dtbo_path = os.path.join(OBJ_TREE, dts_dir, "{}.dtbo".format(dts_name))

    if not os.path.exists(os.path.dirname(temp_dts_path)):
        os.makedirs(os.path.dirname(temp_dts_path), 0o755)

    if not os.path.exists(os.path.dirname(dtbo_path)):
        os.makedirs(os.path.dirname(dtbo_path), 0o755)

    print("Building: {} ...".format(dtbo_path))
    if preprocessing_dts:
        # use cpp expand C marcos
        exec_cmd("cpp {base_args} {dts} > {decomp_dts}".format(base_args=cpp_base_args, dts=dts_abs_path, decomp_dts=decomp_dts_path))
        # use dtc build dtbo
        exec_cmd("{dtc} -I dts -O dts -s -o {temp_dts} {decomp_dts}".format(dtc=DTC_PATH, temp_dts=temp_dts_path, decomp_dts=decomp_dts_path))
        exec_cmd("{dtc} -I dts -O dtb -@ -o {dtbo} {temp_dts}".format(dtc=DTC_PATH, dtbo=dtbo_path, temp_dts=temp_dts_path))
    else:
        exec_cmd("{dtc} -I dts -O dtb -s -@ -o {dtbo} {dts}".format(dtc=DTC_PATH, dtbo=dtbo_path, dts=dts_abs_path))

    return dtbo_path

def collect_all_dtbo(configs, args):
    for entry_name in configs["entries"]:
        if (not "source" in configs["entries"][entry_name]):
            raise TypeError("{} not property 'source'".format(entry_name))

        source_prop = configs["entries"][entry_name]["source"]
        if (os.path.splitext(source_prop)[-1] == ".dts"):
            dtbo_path = build_dtbo(source_prop, not args.no_preprocessing_dts)
        elif (os.path.splitext(source_prop)[-1] == ".dtb") or (os.path.splitext(source_prop)[-1] == ".dtbo"):
            dtbo_path = str(pathlib.Path(os.path.join(SRC_TREE, source_prop)))
            print("Using: {} ...".format(dtbo_path))
        else:
            raise NotImplementedError("Not recognize {}".format(source_prop))

        # add 'dtbo' prop which will read by function 'make_dtbo_image'
        configs["entries"][entry_name].update({"dtbo":dtbo_path})

def parse_args():
    parser = argparse.ArgumentParser(description='SigmaStar build dtbo image tool')
    parser.add_argument("-c", '--config', help="specify config file", required=True)
    parser.add_argument("-o", '--out', help="specify output path")
    parser.add_argument('--no-preprocessing_dts', action="store_true", help="disable preprocessing .dts")
    parser.add_argument('--trace', action="store_true", help="print tracing information")
    args = parser.parse_args()

    if not os.path.exists(args.config):
        raise FileNotFoundError(args.config)

    return args

def main():
    global SRC_TREE
    global OBJ_TREE
    global DTC_PATH
    global MKDTIMG_PATH
    global enable_tracing_log

    args = parse_args()

    # Init global vars
    if os.getenv('srctree'):
        SRC_TREE = os.path.abspath(os.getenv('srctree'))
    else:
        SRC_TREE = os.path.abspath(".")

    if os.getenv('objtree'):
        OBJ_TREE = os.path.abspath(os.getenv('objtree'))
    else:
        OBJ_TREE = os.path.abspath(".")

    if None != args.out:
        args.out = os.path.abspath(args.out)
    else:
        args.out = os.path.abspath(".")

    if args.trace == True:
        enable_tracing_log = True

    if platform.system().lower() == 'windows':
        DTC_PATH = os.path.join(SCRIPT_PATH, "tools", "windows", "mingw-w64-x86_64-dtc-1.7.0-1-any", "dtc.exe")
        MKDTIMG_PATH = os.path.join(SCRIPT_PATH, "tools", "windows", "mkdtboimg.py")
        MKDTIMG_PATH = "python.exe " + MKDTIMG_PATH
    elif platform.system().lower() == 'linux':
        DTC_PATH = os.path.join(SCRIPT_PATH, "tools", "linux", "dtc")
        MKDTIMG_PATH = os.path.join(SCRIPT_PATH, "tools", "linux", "mkdtimg")

    if enable_tracing_log:
        print("config:", args.config)
        print("srctree:", SRC_TREE)
        print("objtree:", OBJ_TREE)
        print("output dir:", args.out)

    # Open config file
    with open(args.config) as config_file_handle:
        configs = json.load(config_file_handle)

    # Build all dtbo
    collect_all_dtbo(configs, args)

    # Build dtbo.img
    make_dtbo_image(configs, args)

if __name__ == '__main__':
    main()
