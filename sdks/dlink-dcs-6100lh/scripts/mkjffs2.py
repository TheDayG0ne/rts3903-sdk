#!/usr/bin/env python
# -*- coding:utf-8 -*-

import os
import mtdpart as mp

def send_cmd(cmd):
    print cmd
    os.system(cmd)

def pathj(dname, bname):
    return os.path.join(dname, bname)

def create_jffs2(host_mkjffs2, dname, size, dst_name):
    fname = pathj(dname, ".fs_state")
    if not os.path.exists(fname):
        cmd = "ln -sf 2 %s" % (fname)
        send_cmd(cmd)
    cmd = "%s -r %s -e 0x10000 --pad=0x%x -l -o %s" % (host_mkjffs2, dname, size, dst_name)
    send_cmd(cmd)

def mkjffs2_py(output_dir, scripts_directory):
    images_dir = output_dir + "/images"
    host_mkjffs2 = output_dir + "/host/sbin/mkfs.jffs2"
    default_config = output_dir + "/build/uboot-custom/board/realtek/rlxboard/partition.ini"
    dst_jffs = images_dir + "/jffs2.bin"
    ps = mp.Parts(default_config)
    eb_size = ps.sector_size
    data_addr, data_cnt = ps.get_burn_header("userdata")

    dname = output_dir + "/jffs2"
    size = data_cnt * eb_size
    if not os.path.exists(dname):
        print "JFFS directory not exist"
        exit(0)

    create_jffs2(host_mkjffs2, dname, size, dst_jffs)

def mydlink_py(output_dir, scripts_directory):
    images_dir = output_dir + "/images"
    host_mkjffs2 = output_dir + "/host/sbin/mkfs.jffs2"
    default_config = output_dir + "/build/uboot-custom/board/realtek/rlxboard/partition.ini"
    dst_jffs = images_dir + "/mydlink.bin"
    ps = mp.Parts(default_config)
    eb_size = ps.sector_size
    data_addr, data_cnt = ps.get_burn_header("userdata2")

    dname = output_dir + "/mydlink"
    size = data_cnt * eb_size
    if not os.path.exists(dname):
        print "mydlink directory not exist"
        exit(0)

    create_jffs2(host_mkjffs2, dname, size, dst_jffs)
    
def conf_py(output_dir, scripts_directory):
    images_dir = output_dir + "/images"
    host_mkjffs2 = output_dir + "/host/sbin/mkfs.jffs2"
    default_config = output_dir + "/build/uboot-custom/board/realtek/rlxboard/partition.ini"
    dst_jffs = images_dir + "/conf.bin"
    ps = mp.Parts(default_config)
    eb_size = ps.sector_size
    data_addr, data_cnt = ps.get_burn_header("userdata3")

    dname = output_dir + "/conf"
    size = data_cnt * eb_size
    if not os.path.exists(dname):
        print "conf directory not exist"
        exit(0)

    create_jffs2(host_mkjffs2, dname, size, dst_jffs)