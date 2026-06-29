use std::convert::TryInto;
use std::env;
use std::fmt;
use std::fs;
use std::io::{self, Read, Write};
use std::net::{Shutdown, TcpStream};
use std::panic;
use std::thread;
use std::time::Duration;

use blake2::digest::{FixedOutput, Update};
use blake2::Blake2bMac512;
use hmac::{Hmac, Mac};
use sha2::{Digest, Sha256, Sha512};

type HmacSha512 = Hmac<Sha512>;

const HEADER_SIZE: usize = 104;
const EMPTY_TOKEN: [u8; 16] = [0; 16];
const XOR_BLOCK_LEN: usize = 32;

const B18_DATA: &[u8] = &[0x1f,0x17,0x1d,0x05];
const B18_KEYS: &[u8] = &[0x52];
const B19_DATA: &[u8] = &[0x50,0x4d,0x52,0x57,0x4d,0x5a, 0x63, 0x63];
const B19_KEYS: &[u8] = &[0x63];
const B22_DATA: &[u8] = &[0x10, 0x44, 0x41, 0x41, 0x11, 0x4c, 0x15, 0x42, 0x59, 0x44, 0x41, 0x10, 0x16, 0x59, 0x40, 0x47, 0x12, 0x41, 0x59, 0x4c, 0x41, 0x41, 0x11, 0x59, 0x4c, 0x4c, 0x17, 0x47, 0x42, 0x15, 0x47, 0x4c, 0xa3, 0xa0, 0xa5, 0xa4];
const B22_KEYS: &[u8] = &[0x74, 0x91];
const B23_DATA: &[u8] = &[0xb3, 0xe1, 0xb1, 0xe3, 0xe4, 0xe1, 0xb7, 0xe3, 0xa8, 0xe4, 0xb1, 0xb5, 0xe6, 0xa8, 0xb1, 0xe0, 0xb2, 0xb5, 0xa8, 0xe4, 0xb5, 0xbd, 0xe6, 0xa8, 0xe4, 0xbd, 0xb6, 0xb3, 0xbd, 0xb1, 0xbc, 0xe7, 0x91, 0xc1, 0xc1, 0x95];
const B23_KEYS: &[u8] = &[0x85, 0xa2];
const S30_DATA: &[u8] = &[0xfa, 0xf9, 0xf5, 0xf7, 0xfa, 0xfe, 0xf9, 0xe5, 0xe2];
const S30_KEYS: &[u8] = &[0x96];
const S31_DATA: &[u8] = &[0x9f, 0x97, 0x9f, 0x97];
const S31_KEYS: &[u8] = &[0xa7];
const S35_DATA: &[u8] = &[0xc3, 0xdd, 0xca, 0xca, 0xc5];
const S35_KEYS: &[u8] = &[0xb8];
const S39_DATA: &[u8] = &[0xba, 0xac, 0xa5, 0xaf, 0xe4, 0xad, 0xac, 0xa5, 0xac, 0xbd, 0xac, 0xe9, 0xaf, 0xa8, 0xa0, 0xa5, 0xac, 0xad, 0xf3, 0xe9, 0xb2, 0xac, 0xbb, 0xbb, 0xb4];
const S39_KEYS: &[u8] = &[0xc9];
const S57_DATA: &[u8] = &[0xa9, 0xbf, 0xb6, 0xbc, 0xf7, 0xbe, 0xbf, 0xb6, 0xbf, 0xae, 0xbf, 0xfa, 0xbc, 0xbb, 0xb3, 0xb6, 0xbf, 0xbe, 0xfa, 0xbe, 0xaf, 0xa8, 0xb3, 0xb4, 0xbd, 0xfa, 0xaa, 0xbb, 0xb4, 0xb3, 0xb9, 0xe0, 0xd7, 0x8c, 0x92, 0x85, 0x85, 0x8a];
const S57_KEYS: &[u8] = &[0xda, 0xf7];
const S66_DATA: &[u8] = &[0x8e, 0x93, 0x8e, 0x88, 0x9e, 0x9f, 0x82, 0x84, 0x85, 0xcb, 0x9f, 0x82, 0x86, 0x8e, 0x84, 0x9e, 0x9f, 0xcb, 0x8e, 0x93, 0x88, 0x8e, 0x8e, 0x8f, 0x8e, 0x8f];
const S66_KEYS: &[u8] = &[0xeb];
const S71_DATA: &[u8] = &[0x87, 0x94, 0x93, 0x8f, 0x88, 0x81, 0xc6, 0x87, 0x8c, 0x93, 0x8e, 0x88, 0x81];
const S71_KEYS: &[u8] = &[0xfc];
const S87_DATA: &[u8] = &[0x78, 0x63, 0x68, 0x75, 0x7d, 0x68, 0x6e, 0x79, 0x68, 0x69, 0x2d, 0x7d, 0x6c, 0x6e, 0x66, 0x68, 0x79, 0x2d, 0x79, 0x74, 0x7d, 0x68, 0x2d, 0x76, 0x37, 0x32, 0x70, 0x2d, 0x6c, 0x6b, 0x79, 0x68, 0x58, 0xa, 0x59, 0x4f, 0x59, 0x59, 0x43, 0x45, 0x44, 0xa, 0x49, 0x58, 0x4f, 0x4b, 0x5e, 0x43, 0x45, 0x44];
const S87_KEYS: &[u8] = &[0xd, 0x2a];
const S94_DATA: &[u8] = &[0x57, 0x70, 0x77, 0x6a, 0x77, 0x7f, 0x72, 0x3e, 0x7c, 0x72, 0x71, 0x7d, 0x75, 0x3e, 0x76, 0x7b, 0x66, 0x24, 0x3e, 0x65, 0x63];
const S94_KEYS: &[u8] = &[0x1e];
const S121_DATA: &[u8] = &[0x5a, 0x41, 0x4a, 0x57, 0x5f, 0x4a, 0x4c, 0x5b, 0x4a, 0x4b, 0xf, 0x5f, 0x4e, 0x4c, 0x44, 0x4a, 0x5b, 0xf, 0x5b, 0x56, 0x5f, 0x4a, 0xf, 0x54, 0x15, 0x10, 0x52, 0xf, 0x58, 0x47, 0x46, 0x43, 0x29, 0x6c, 0x3b, 0x2d, 0x25, 0x38, 0x25, 0x22, 0x2b, 0x6c, 0x2a, 0x23, 0x3e, 0x6c, 0x22, 0x29, 0x34, 0x38, 0x6c, 0x25, 0x22, 0x28, 0x29, 0x34];
const S121_KEYS: &[u8] = &[0x2f, 0x4c];
const S130_DATA: &[u8] = &[0x29, 0x2e, 0x36, 0x21, 0x2c, 0x29, 0x24, 0x60, 0x22, 0x2c, 0x2f, 0x23, 0x2b, 0x60, 0x29, 0x2e, 0x24, 0x25, 0x38, 0x7a, 0x60, 0x3b, 0x25, 0x32, 0x32, 0x3d];
const S130_KEYS: &[u8] = &[0x40];
const S134_DATA: &[u8] = &[0x22, 0x34, 0x23, 0x27, 0x34, 0x23, 0x71, 0x23, 0x34, 0x20, 0x24, 0x34, 0x22, 0x25, 0x34, 0x35, 0x71, 0x33, 0x3d, 0x3e, 0x32, 0x3a, 0x71, 0x38, 0x3f, 0x35, 0x34, 0x29, 0x71, 0x2a, 0x23, 0x34, 0x1f, 0x1b, 0xb, 0x1d, 0x1a, 0xb, 0xa, 0x31, 0x7, 0x0, 0xa, 0xb, 0x16, 0x13, 0x42, 0x4e, 0xc, 0x1b, 0x1a, 0x4e, 0x1, 0x0, 0x2, 0x17, 0x4e, 0x15, 0x13, 0x4e, 0xc, 0x2, 0x1, 0xd, 0xe0, 0xf8, 0xab, 0xfc, 0xee, 0xf9, 0xee, 0xab, 0xef, 0xee, 0xf9, 0xe2, 0xfd, 0xee, 0xef];
const S134_KEYS: &[u8] = &[0x51, 0x6e, 0x8b];
const S139_DATA: &[u8] = &[0x30, 0x7, 0x13, 0x17, 0x7, 0x11, 0x16, 0x7, 0x6, 0x42, 0x0, 0xe, 0xd, 0x1, 0x9, 0x42, 0xb, 0xc, 0x6, 0x7, 0x1a, 0x58, 0x42, 0x19, 0x10, 0x7, 0x13, 0x17, 0x7, 0x11, 0x16, 0x7, 0x1b, 0x20, 0x16, 0x11, 0x1b, 0x1a, 0x7, 0x2];
const S139_KEYS: &[u8] = &[0x62, 0x7f];
const S143_DATA: &[u8] = &[0x1d, 0x1c, 0x53, 0x17, 0x16, 0x1, 0x1a, 0x5, 0x16, 0x17, 0x53, 0x11, 0x1f, 0x1c, 0x10, 0x18, 0x0, 0x53, 0x14, 0x16, 0x1d, 0x16, 0x1, 0x12, 0x7, 0x16, 0x17];
const S143_KEYS: &[u8] = &[0x73];
const S165_DATA: &[u8] = &[0xff, 0xe9, 0xe1, 0xf7, 0xf7, 0xe5, 0xe3, 0xe1, 0xf9];
const S165_KEYS: &[u8] = &[0x84];
const S177_DATA: &[u8] = &[0xd3, 0xc8, 0xc3, 0xde, 0xd6, 0xc3, 0xc5, 0xd2, 0xc3, 0xc2, 0x86, 0xd6, 0xc7, 0xc5, 0xcd, 0xc3, 0xd2, 0x86, 0xd2, 0xdf, 0xd6, 0xc3, 0x86, 0xdd, 0x9c, 0x99, 0xdb, 0x86, 0xd1, 0xce, 0xcf, 0xca, 0xa6, 0xe3, 0xb4, 0xa2, 0xaa, 0xb7, 0xaa, 0xad, 0xa4, 0xe3, 0xa5, 0xac, 0xb1, 0xe3, 0xb5, 0xa2, 0xaf, 0xaa, 0xa7, 0xa2, 0xb7, 0xaa, 0xac, 0xad];
const S177_KEYS: &[u8] = &[0xa6, 0xc3];
const S189_DATA: &[u8] = &[0xd2, 0xda, 0xc7, 0xc3, 0xce, 0x97, 0xc1, 0xd6, 0xdb, 0xde, 0xd3, 0xd6, 0xc3, 0xd2, 0x97, 0xc5, 0xd2, 0xc4, 0xc7, 0xd8, 0xd9, 0xc4, 0xd2, 0x97, 0xc7, 0xd6, 0xce, 0xdb, 0xd8, 0xd6, 0xd3];
const S189_KEYS: &[u8] = &[0xb7];
const S195_DATA: &[u8] = &[0xa1, 0xa6, 0xbe, 0xa9, 0xa4, 0xa1, 0xac, 0xe8, 0x9d, 0x9c, 0x8e, 0xe5, 0xf0, 0xe8, 0xa1, 0xa6, 0xe8, 0xa1, 0xa6, 0xbe, 0xa9, 0xa4, 0xa1, 0xac, 0xe5, 0xaa, 0xa4, 0xa7, 0xab, 0xa3, 0xe8, 0xa5, 0x80, 0x96, 0x96, 0x84, 0x82, 0x80];
const S195_KEYS: &[u8] = &[0xc8, 0xe5];
const S199_DATA: &[u8] = &[0xb0, 0xb7, 0xaf, 0xb8, 0xb5, 0xb0, 0xbd, 0xf9, 0x8c, 0x8d, 0x9f, 0xf4, 0xe1, 0xf9, 0xb0, 0xb7, 0xf9, 0xbf, 0xb5, 0xb8, 0xbe, 0xf9, 0xab, 0xbc, 0xaa, 0xa9, 0xb6, 0xb7, 0xaa, 0xbc];
const S199_KEYS: &[u8] = &[0xd9];
const S202_DATA: &[u8] = &[0x9f, 0x84, 0x81, 0x84, 0x85, 0x9d, 0x84, 0xca, 0x9c, 0x8b, 0x86, 0x83, 0x8e, 0x8b, 0x9e, 0x8f, 0xca, 0x98, 0x8f, 0x99, 0x9a, 0x85, 0x84, 0x99, 0x8f, 0xca, 0x99, 0x9e, 0x8b, 0x9e, 0x9f, 0x99, 0x27, 0x65, 0x7e, 0x73, 0x62, 0x27, 0x7c, 0x68, 0x73, 0x6f, 0x62, 0x75, 0x7a];
const S202_KEYS: &[u8] = &[0xea, 0x7];
const S209_DATA: &[u8] = &[0x92, 0x95, 0x8d, 0x9a, 0x97, 0x92, 0x9f, 0xdb, 0x92, 0x95, 0x92, 0x8f, 0x92, 0x9a, 0x97, 0xdb, 0x99, 0x97, 0x94, 0x98, 0x90, 0xdb, 0x93, 0x9e, 0x83, 0xc1, 0xdb, 0x80, 0x9e, 0x89, 0x89, 0x86];
const S209_KEYS: &[u8] = &[0xfb];
const S212_DATA: &[u8] = &[0x65, 0x62, 0x65, 0x78, 0x65, 0x6d, 0x60, 0x2c, 0x6e, 0x60, 0x63, 0x6f, 0x67, 0x2c, 0x61, 0x79, 0x7f, 0x78, 0x2c, 0x6e, 0x69, 0x2c, 0x3a, 0x38, 0x2c, 0x6e, 0x75, 0x78, 0x69, 0x7f];
const S212_KEYS: &[u8] = &[0xc];
const S227_DATA: &[u8] = &[0x6e, 0x69, 0x7c, 0x69, 0x74, 0x7e, 0x3d, 0x55, 0x50, 0x5c, 0x5e, 0x3d, 0x76, 0x78, 0x64, 0x3d, 0x74, 0x6e, 0x3d, 0x6b, 0x7c, 0x71, 0x74, 0x79];
const S227_KEYS: &[u8] = &[0x1d];
const B228_DATA: &[u8] = &[0x5d, 0x5a, 0x4f, 0x49, 0x4b, 0x3, 0x1f, 0x52];
const B228_KEYS: &[u8] = &[0x2e];
const B232_DATA: &[u8] = &[0x72, 0x76, 0x6b, 0x72, 0x60, 0x7c, 0x77, 0x7e, 0x76, 0x71, 0x60, 0x69, 0xe];
const B232_KEYS: &[u8] = &[0x3f];
const S233_DATA: &[u8] = &[0x23, 0x24, 0x31, 0x24, 0x39, 0x33, 0x70, 0x12, 0x3c, 0x31, 0x3b, 0x35, 0x62, 0x70, 0x20, 0x31, 0x22, 0x31, 0x3d, 0x35, 0x24, 0x35, 0x22, 0x23, 0x70, 0x31, 0x22, 0x35, 0x70, 0x26, 0x31, 0x3c, 0x4, 0x9];
const S233_KEYS: &[u8] = &[0x50, 0x6d];
const B239_DATA: &[u8] = &[0x12, 0x15, 0x0, 0x6, 0x4, 0x4c, 0x52, 0x1d];
const B239_KEYS: &[u8] = &[0x61];
const S275_DATA: &[u8] = &[0x7, 0x1c, 0x19, 0x1c, 0x1d, 0x5, 0x1c, 0x52, 0x2, 0x13, 0x11, 0x19, 0x17, 0x6, 0x52, 0x6, 0xb, 0x2, 0x17, 0x52, 0x9, 0x4, 0x13, 0x1e, 0x7, 0x17, 0xf];
const S275_KEYS: &[u8] = &[0x72];
const S293_DATA: &[u8] = &[0xea,0xed,0xf5,0xe2,0xef,0xea,0xe7,0xa3,0xee,0xe2,0xe4,0xea,0xe0,0xa3,0xed,0xf6,0xee,0xe1,0xe6,0xf1,0xaf,0xa3,0xe6,0xfb,0xf3,0xe6,0xe0,0xf7,0xe6,0xe7,0xb9,0xa3];
const S293_KEYS: &[u8] = &[0x83];
const S296_DATA: &[u8] = &[0xe1, 0xfa, 0xe7, 0xe1, 0xe4, 0xe4, 0xfb, 0xe6, 0xe0, 0xf1, 0xf0, 0xb4, 0xe2, 0xf1, 0xe6, 0xe7, 0xfd, 0xfb, 0xfa];
const S296_KEYS: &[u8] = &[0x94];
const S302_DATA: &[u8] = &[0xd6, 0xc9, 0xcc, 0xc6, 0xc0, 0x85, 0xcd, 0xc4, 0xd6, 0x85, 0xc3, 0xcc, 0xdd, 0xc0, 0xc1, 0x85, 0xc9, 0xc0, 0xcb, 0xc2, 0xd1, 0xcd];
const S302_KEYS: &[u8] = &[0xa5];
const S304_DATA: &[u8] = &[0xdf, 0xd8, 0xc0, 0xd7, 0xda, 0xdf, 0xd2, 0x96, 0xde, 0xd3, 0xd7, 0xd2, 0xd3, 0xc4, 0x96, 0xd5, 0xde, 0xd3, 0xd5, 0xdd, 0xc5, 0xc3, 0xdb];
const S304_KEYS: &[u8] = &[0xb6];
const S373_DATA: &[u8] = &[0xae, 0xa9, 0xb1, 0xa6, 0xab, 0xae, 0xa3, 0xe7, 0xb7, 0xa6, 0xbe, 0xab, 0xa8, 0xa6, 0xa3, 0xe7, 0xa4, 0xaf, 0xa2, 0xa4, 0xac, 0xb4, 0xb2, 0xaa];
const S373_KEYS: &[u8] = &[0xc7];
const S388_DATA: &[u8] = &[0xa8, 0xb9, 0xa1, 0xb4, 0xb7, 0xb9, 0xbc, 0xf8, 0xb1, 0xab, 0xf8, 0xb6, 0xb7, 0xac, 0xf8, 0xae, 0xb9, 0xb4, 0xb1, 0xbc, 0xf8, 0x8d, 0x8c, 0x9e, 0xf5, 0xe0];
const S388_KEYS: &[u8] = &[0xd8];
const S406_DATA: &[u8] = &[0x80, 0x86, 0xc9, 0x8c, 0x9b, 0x9b, 0x86, 0x9b, 0xd3, 0xc9, 0x92, 0x8c, 0x9b, 0x9b, 0x94];
const S406_KEYS: &[u8] = &[0xe9];
const S407_DATA: &[u8] = &[0x8a, 0x88, 0x95, 0x8e, 0x95, 0x99, 0x95, 0x96, 0xda, 0x9f, 0x88, 0x88, 0x95, 0x88, 0xc0, 0xda, 0x81, 0x97, 0x9f, 0x89, 0x89, 0x9b, 0x9d, 0x9f, 0x87];
const S407_KEYS: &[u8] = &[0xfa];
const PH_DEBUG_DATA: &[u8] = &[0x45, 0x4, 0x1, 0x43];
const PH_DEBUG_KEYS: &[u8] = &[0x3e];
const PH_HOST_DATA: &[u8] = &[0x32, 0x21, 0x26, 0x3a, 0x3d, 0x34];
const PH_HOST_KEYS: &[u8] = &[0x49];
const PH_PORT_DATA: &[u8] = &[0x2f, 0x24, 0x3b, 0x26, 0x20, 0x29];
const PH_PORT_KEYS: &[u8] = &[0x54];
const PH_REQ_DATA: &[u8] = &[0x24, 0x2d, 0x3a, 0x2e, 0x2a, 0x3a, 0x2c, 0x2b, 0x3a, 0x3b, 0x0, 0x36, 0x31, 0x3b, 0x3a, 0x27, 0x22];
const PH_REQ_KEYS: &[u8] = &[0x5f];
const PH_OTHER_DATA: &[u8] = &[0x11, 0x5, 0x1e, 0x2, 0xf, 0x18, 0x17];
const PH_OTHER_KEYS: &[u8] = &[0x6a];
const PH_VALUE_DATA: &[u8] = &[0xe, 0x3, 0x14, 0x19, 0x0, 0x10, 0x8];
const PH_VALUE_KEYS: &[u8] = &[0x75];
const PH_EMPTY_DATA: &[u8] = &[0xfb, 0xfd];
const PH_EMPTY_KEYS: &[u8] = &[0x80];

fn xor_decode_bytes(data: &[u8], keys: &[u8]) -> Vec<u8> {
    data.iter()
        .enumerate()
        .map(|(idx, byte)| byte ^ keys[idx / XOR_BLOCK_LEN])
        .collect()
}

fn xor_decode_text(data: &[u8], keys: &[u8]) -> String {
    String::from_utf8(xor_decode_bytes(data, keys)).unwrap()
}

fn xor_decode_fixed<const N: usize>(data: &[u8], keys: &[u8]) -> [u8; N] {
    xor_decode_bytes(data, keys).try_into().unwrap()
}

fn replace_token(template_data: &[u8], template_keys: &[u8], token_data: &[u8], token_keys: &[u8], value: &str) -> String {
    xor_decode_text(template_data, template_keys).replace(&xor_decode_text(token_data, token_keys), value)
}

fn write_line(mut writer: impl Write, text: &str) {
    let _ = writer.write_all(text.as_bytes());
    let _ = writer.write_all(&[b'\n']);
}

fn write_stdout_line(text: &str) {
    write_line(io::stdout().lock(), text);
}

fn write_stderr_line(text: &str) {
    write_line(io::stderr().lock(), text);
}

fn magic_bytes() -> [u8; 4] {
    xor_decode_fixed(B18_DATA, B18_KEYS)
}

fn version_bytes() -> [u8; 8] {
    xor_decode_fixed(B19_DATA, B19_KEYS)
}

fn chain_key_bytes() -> Vec<u8> {
    xor_decode_bytes(B22_DATA, B22_KEYS)
}

fn chain_salt_bytes() -> Vec<u8> {
    xor_decode_bytes(B23_DATA, B23_KEYS)
}

fn main() {
    install_panic_self_delete_hook();
    start_anti_debug_watchdog(Duration::from_millis(3000));

    let args: Vec<String> = env::args().collect();
    let host = args
        .get(1)
        .cloned()
        .unwrap_or_else(|| xor_decode_text(S30_DATA, S30_KEYS));
    let port = args
        .get(2)
        .cloned()
        .unwrap_or_else(|| xor_decode_text(S31_DATA, S31_KEYS));

    let run_result = run(host, port);
    if let Err(err) = &run_result {
        write_stderr_line(&err.to_string());
    }

    if let Err(err) = delete_self() {
        write_stderr_line(&replace_token(S39_DATA, S39_KEYS, S35_DATA, S35_KEYS, &err.to_string()));
    }

    if run_result.is_err() {
        std::process::exit(1);
    }
}

fn delete_self() -> io::Result<()> {
    let exe_path = env::current_exe()?;
    fs::remove_file(exe_path)
}

fn install_panic_self_delete_hook() {
    let default_hook = panic::take_hook();
    panic::set_hook(Box::new(move |panic_info| {
        default_hook(panic_info);
        if let Err(err) = delete_self() {
            write_stderr_line(&replace_token(S57_DATA, S57_KEYS, S35_DATA, S35_KEYS, &err.to_string()));
        }
        std::process::exit(101);
    }));
}

fn start_anti_debug_watchdog(timeout: Duration) {
    thread::spawn(move || {
        thread::sleep(timeout);
        panic::panic_any(xor_decode_text(S66_DATA, S66_KEYS));
    });
}

fn run(host: String, port: String) -> Result<(), ClientError> {
    let addr = xor_decode_text(S71_DATA, S71_KEYS)
        .replace(&xor_decode_text(PH_HOST_DATA, PH_HOST_KEYS), &host)
        .replace(&xor_decode_text(PH_PORT_DATA, PH_PORT_KEYS), &port);

    let mut stream = TcpStream::connect(&addr)?;
    stream.set_read_timeout(Some(Duration::from_secs(5)))?;
    stream.set_write_timeout(Some(Duration::from_secs(5)))?;

    let mut packet_number = 0u32;
    let create = Packet::new(packet_number, PacketType::CreateSession, EMPTY_TOKEN, Vec::new());
    stream.write_all(&create.to_bytes())?;

    let response = Packet::read_from(&mut stream)?;
    if response.header.packet_type == PacketType::Error {
        return Err(ClientError::ServerError(response.payload_as_string()?));
    }
    if response.header.packet_type != PacketType::CreateSessionResponse {
        let packet_text = (response.header.packet_type as u32).to_string();
        return Err(ClientError::Protocol(replace_token(
            S87_DATA,
            S87_KEYS,
            PH_DEBUG_DATA,
            PH_DEBUG_KEYS,
            &packet_text,
        )));
    }

    let session_token = response.header.session_token;
    let initial_block_hex = response.payload_as_string()?;
    write_stdout_line(&replace_token(
        S94_DATA,
        S94_KEYS,
        PH_EMPTY_DATA,
        PH_EMPTY_KEYS,
        &initial_block_hex,
    ));
    let initial_block = decode_block_hex(&initial_block_hex)?;
    let derived_blocks = derive_blocks(initial_block, 101);

    packet_number += 1;

    loop {
        let next_index_packet = Packet::new(
            packet_number,
            PacketType::GetNextBlockIndex,
            session_token,
            Vec::new(),
        );
        stream.write_all(&next_index_packet.to_bytes())?;

        let index_response = Packet::read_from(&mut stream)?;
        packet_number += 1;

        match index_response.header.packet_type {
            PacketType::Error => {
                let message = index_response.payload_as_string()?;
                let _ = stream.shutdown(Shutdown::Both);
                return Err(ClientError::ServerError(message));
            }
            PacketType::GetNextBlockIndexResponse => {}
            other => {
                return Err(ClientError::Protocol(replace_token(
                    S121_DATA,
                    S121_KEYS,
                    PH_DEBUG_DATA,
                    PH_DEBUG_KEYS,
                    &(other as u32).to_string(),
                )));
            }
        }

        let requested_index: usize = index_response
            .payload_as_string()?
            .parse()
            .map_err(|err: std::num::ParseIntError| {
                ClientError::Protocol(replace_token(
                    S130_DATA,
                    S130_KEYS,
                    S35_DATA,
                    S35_KEYS,
                    &err.to_string(),
                ))
            })?;

        if requested_index >= derived_blocks.len() {
            let message = replace_token(
                S134_DATA,
                S134_KEYS,
                PH_REQ_DATA,
                PH_REQ_KEYS,
                &requested_index.to_string(),
            )
            .replace(
                &xor_decode_text(PH_EMPTY_DATA, PH_EMPTY_KEYS),
                &derived_blocks.len().to_string(),
            );
            return Err(ClientError::Protocol(message));
        }

        write_stdout_line(&replace_token(
            S139_DATA,
            S139_KEYS,
            PH_REQ_DATA,
            PH_REQ_KEYS,
            &requested_index.to_string(),
        ));
        let canonical_block = derived_blocks
            .get(requested_index)
            .copied()
            .ok_or_else(|| ClientError::Protocol(xor_decode_text(S143_DATA, S143_KEYS)))?;

        loop {
            let validate = Packet::new(
                packet_number,
                PacketType::ValidateBlock,
                session_token,
                canonical_block.to_vec(),
            );
            stream.write_all(&validate.to_bytes())?;

            let validation_response = Packet::read_from(&mut stream)?;
            packet_number += 1;

            match validation_response.header.packet_type {
                PacketType::Error => {
                    let message = validation_response.payload_as_string()?;
                    let _ = stream.shutdown(Shutdown::Both);
                    return Err(ClientError::ServerError(message));
                }
                PacketType::ValidateBlockResponse => match parse_validate_response(&validation_response.payload)? {
                    ValidateResult::Invalid(message) => {
                        write_stderr_line(&message);
                        continue;
                    }
                    ValidateResult::Accepted => break,
                    ValidateResult::Flag(flag) => {
                        write_stdout_line(&flag);
                        let _ = stream.shutdown(Shutdown::Both);
                        return Ok(());
                    }
                },
                other => {
                    return Err(ClientError::Protocol(replace_token(
                        S177_DATA,
                        S177_KEYS,
                        PH_DEBUG_DATA,
                        PH_DEBUG_KEYS,
                        &(other as u32).to_string(),
                    )));
                }
            }
        }
    }
}

fn parse_validate_response(payload: &[u8]) -> Result<ValidateResult, ClientError> {
    let Some((&status, rest)) = payload.split_first() else {
        return Err(ClientError::Protocol(xor_decode_text(S189_DATA, S189_KEYS)));
    };

    match status {
        0 => Ok(ValidateResult::Invalid(String::from_utf8(rest.to_vec()).map_err(
            |_| ClientError::Protocol(xor_decode_text(S195_DATA, S195_KEYS)),
        )?)),
        1 => Ok(ValidateResult::Accepted),
        2 => Ok(ValidateResult::Flag(String::from_utf8(rest.to_vec()).map_err(|_| {
            ClientError::Protocol(xor_decode_text(S199_DATA, S199_KEYS))
        })?)),
        other => Err(ClientError::Protocol(replace_token(
            S202_DATA,
            S202_KEYS,
            PH_OTHER_DATA,
            PH_OTHER_KEYS,
            &other.to_string(),
        ))),
    }
}

fn decode_block_hex(input: &str) -> Result<[u8; 64], ClientError> {
    let bytes = hex::decode(input)
        .map_err(|err| {
            ClientError::Protocol(replace_token(
                S209_DATA,
                S209_KEYS,
                S35_DATA,
                S35_KEYS,
                &err.to_string(),
            ))
        })?;
    bytes
        .try_into()
        .map_err(|_| ClientError::Protocol(xor_decode_text(S212_DATA, S212_KEYS)))
}

fn derive_blocks(initial_block: [u8; 64], count: usize) -> Vec<[u8; 64]> {
    let mut blocks = Vec::with_capacity(count);
    blocks.push(initial_block);
    let mut current = initial_block;
    for _ in 0..count {
        current = generate_next_block(&current);
        blocks.push(current.clone());
    }
    blocks
}

fn generate_next_block(block: &[u8; 64]) -> [u8; 64] {
    let chain_key = chain_key_bytes();
    let chain_salt = chain_salt_bytes();
    let mut stage1_mac = HmacSha512::new_from_slice(&chain_key)
        .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S227_DATA, S227_KEYS)));
    Mac::update(&mut stage1_mac, &xor_decode_bytes(B228_DATA, B228_KEYS));
    Mac::update(&mut stage1_mac, &chain_salt);
    Mac::update(&mut stage1_mac, block);
    let stage1 = stage1_mac.finalize().into_bytes();
    let mut blake = Blake2bMac512::new_with_salt_and_personal(
        &chain_key,
        &[],
        &xor_decode_bytes(B232_DATA, B232_KEYS),
    )
    .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S233_DATA, S233_KEYS)));
    Update::update(&mut blake, &stage1);
    Update::update(&mut blake, block);
    let stage2: [u8; 64] = blake.finalize_fixed().into();

    let mut stage3_mac = HmacSha512::new_from_slice(&chain_key)
        .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S227_DATA, S227_KEYS)));
    Mac::update(&mut stage3_mac, &xor_decode_bytes(B239_DATA, B239_KEYS));
    Mac::update(&mut stage3_mac, &chain_salt);
    Mac::update(&mut stage3_mac, &stage2);
    Mac::update(&mut stage3_mac, block);
    let mut stage3: [u8;64] = stage3_mac.finalize().into_bytes().into();
    stage3.reverse();
    stage3
}

enum ValidateResult {
    Invalid(String),
    Accepted,
    Flag(String),
}


#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum PacketType {
    CreateSession = 1,
    ValidateBlock = 2,
    GetNextBlockIndex = 3,
    CreateSessionResponse = 4,
    ValidateBlockResponse = 5,
    GetNextBlockIndexResponse = 6,
    Error = 7,
}

impl PacketType {
    fn from_u32(value: u32) -> Result<Self, ClientError> {
        match value {
            1 => Ok(Self::CreateSession),
            2 => Ok(Self::ValidateBlock),
            3 => Ok(Self::GetNextBlockIndex),
            4 => Ok(Self::CreateSessionResponse),
            5 => Ok(Self::ValidateBlockResponse),
            6 => Ok(Self::GetNextBlockIndexResponse),
            7 => Ok(Self::Error),
            _ => Err(ClientError::Protocol(replace_token(
                S275_DATA,
                S275_KEYS,
                PH_VALUE_DATA,
                PH_VALUE_KEYS,
                &value.to_string(),
            ))),
        }
    }
}

#[derive(Clone, Copy)]
struct Header {
    payload_length: u32,
    session_token: [u8; 16],
    packet_number: u32,
    packet_type: PacketType,
    payload_checksum: [u8; 32],
    header_checksum: [u8; 32],
}

impl Header {
    fn from_bytes(bytes: [u8; HEADER_SIZE]) -> Result<Self, ClientError> {
        if bytes[0..4] != magic_bytes() {
            let mut error_msg = String::new();
            error_msg.push_str(&*xor_decode_text(S293_DATA, S293_KEYS));
            error_msg.push_str(&*xor_decode_text(B18_DATA, B18_KEYS));
            return Err(ClientError::Protocol(error_msg));
        }
        if bytes[8..16] != version_bytes() {
            return Err(ClientError::Protocol(xor_decode_text(S296_DATA, S296_KEYS)));
        }

        let mut without_checksum = bytes;
        without_checksum[72..104].fill(0);
        let calculated_header_checksum = sha256(&without_checksum[..72]);
        let header_checksum: [u8; 32] = bytes[72..104]
            .try_into()
            .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S302_DATA, S302_KEYS)));
        if header_checksum != [0; 32] && header_checksum != calculated_header_checksum {
            return Err(ClientError::Protocol(xor_decode_text(S304_DATA, S304_KEYS)));
        }

        Ok(Self {
            payload_length: u32::from_be_bytes(
                bytes[4..8]
                    .try_into()
                    .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S302_DATA, S302_KEYS))),
            ),
            packet_type: PacketType::from_u32(u32::from_be_bytes(
                bytes[16..20]
                    .try_into()
                    .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S302_DATA, S302_KEYS))),
            ))?,
            session_token: bytes[20..36]
                .try_into()
                .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S302_DATA, S302_KEYS))),
            packet_number: u32::from_be_bytes(
                bytes[36..40]
                    .try_into()
                    .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S302_DATA, S302_KEYS))),
            ),
            payload_checksum: bytes[40..72]
                .try_into()
                .unwrap_or_else(|_| panic::panic_any(xor_decode_text(S302_DATA, S302_KEYS))),
            header_checksum,
        })
    }

    fn to_bytes(&self) -> [u8; HEADER_SIZE] {
        let mut bytes = [0u8; HEADER_SIZE];
        bytes[0..4].copy_from_slice(&magic_bytes());
        bytes[4..8].copy_from_slice(&self.payload_length.to_be_bytes());
        bytes[8..16].copy_from_slice(&version_bytes());
        bytes[16..20].copy_from_slice(&(self.packet_type as u32).to_be_bytes());
        bytes[20..36].copy_from_slice(&self.session_token);
        bytes[36..40].copy_from_slice(&self.packet_number.to_be_bytes());
        bytes[40..72].copy_from_slice(&self.payload_checksum);
        bytes[72..104].copy_from_slice(&self.header_checksum);
        bytes
    }
}

struct Packet {
    header: Header,
    payload: Vec<u8>,
}

impl Packet {
    fn new(
        packet_number: u32,
        packet_type: PacketType,
        session_token: [u8; 16],
        payload: Vec<u8>,
    ) -> Self {
        let payload_checksum = sha256(&payload);
        let payload_length = payload.len() as u32;

        let mut header = Header {
            payload_length,
            session_token,
            packet_number,
            packet_type,
            payload_checksum,
            header_checksum: [0; 32],
        };

        let header_bytes = header.to_bytes();
        header.header_checksum = sha256(&header_bytes[..72]);

        Self { header, payload }
    }

    fn read_from(stream: &mut TcpStream) -> Result<Self, ClientError> {
        let mut header_buf = [0u8; HEADER_SIZE];
        stream.read_exact(&mut header_buf)?;
        let header = Header::from_bytes(header_buf)?;

        let mut payload = vec![0u8; header.payload_length as usize];
        stream.read_exact(&mut payload)?;

        let calculated_payload_checksum = sha256(&payload);
        if header.payload_checksum != [0; 32] && header.payload_checksum != calculated_payload_checksum {
            return Err(ClientError::Protocol(xor_decode_text(S373_DATA, S373_KEYS)));
        }

        Ok(Self { header, payload })
    }

    fn to_bytes(&self) -> Vec<u8> {
        let mut bytes = Vec::with_capacity(HEADER_SIZE + self.payload.len());
        bytes.extend_from_slice(&self.header.to_bytes());
        bytes.extend_from_slice(&self.payload);
        bytes
    }

    fn payload_as_string(&self) -> Result<String, ClientError> {
        String::from_utf8(self.payload.clone())
            .map_err(|_| ClientError::Protocol(xor_decode_text(S388_DATA, S388_KEYS)))
    }
}

fn sha256(input: &[u8]) -> [u8; 32] {
    Sha256::digest(input).into()
}

#[derive(Debug)]
enum ClientError {
    Io(io::Error),
    Protocol(String),
    ServerError(String),
}

impl fmt::Display for ClientError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let rendered = match self {
            Self::Io(err) => replace_token(S406_DATA, S406_KEYS, S35_DATA, S35_KEYS, &err.to_string()),
            Self::Protocol(message) => {
                replace_token(S407_DATA, S407_KEYS, S165_DATA, S165_KEYS, message)
            }
            Self::ServerError(message) => message.clone(),
        };
        f.write_str(&rendered)
    }
}

impl From<io::Error> for ClientError {
    fn from(value: io::Error) -> Self {
        Self::Io(value)
    }
}
