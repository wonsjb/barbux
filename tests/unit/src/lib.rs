#![allow(dead_code)]

#[path = "../../../kernel/rust/src/drivers/block_math.rs"]
pub mod block_math;
#[path = "../../../kernel/rust/src/drivers/net/cksum.rs"]
pub mod cksum;
#[path = "../../../kernel/rust/src/drivers/net/tcp_proto.rs"]
pub mod tcp_proto;
#[path = "../../../kernel/rust/src/fs/vfat_util.rs"]
pub mod vfat_util;

#[path = "../../../lib/LibB/src/crypt.rs"]
pub mod crypt;
#[path = "../../../lib/bcurses/src/color_logic.rs"]
pub mod color_logic;

#[path = "../../../app/calc/src/parser.rs"]
pub mod calc_parser;
#[path = "../../../app/init/src/parser.rs"]
pub mod init_parser;
#[path = "../../../app/loadkeys2/src/keymap.rs"]
pub mod loadkeys_keymap;
#[path = "../../../app/shell/src/parse.rs"]
pub mod shell_parse;
#[path = "../../../app/bed/src/layout.rs"]
pub mod bed_layout;
#[path = "../../../app/httpd/src/http.rs"]
pub mod httpd_http;

#[cfg(test)]
mod tests {
    use crate::bed_layout::{
        advance_vis_col, find_subslice, fit_byte_end, parse_status_cmd, visual_col_at, StatusCmd,
    };
    use crate::block_math::{compute_block_offset_pure, BlockOffsetPlan};
    use crate::calc_parser::{eval_line, CalcErr};
    use crate::cksum::inet_cksum_slice;
    use crate::color_logic::{
        compute_vga_mode, sanitize_console_byte, ColorTable, ATTR_BLINK, ATTR_BOLD, ATTR_INVIS,
        ATTR_REVERSE, COLOR_BLACK, COLOR_BLUE, COLOR_RED, COLOR_WHITE, COLOR_YELLOW,
    };
    use crate::crypt::crypt_bytes;
    use crate::httpd_http::{
        find_header_end, format_response_headers, parse_request_line, route_request, HttpMethod,
        HttpRequest, HttpResponsePlan, HttpStatus, RouteBody, BAD_REQUEST_HTML, CONTENT_TYPE_HTML,
        METHOD_NOT_ALLOWED_HTML, NOT_FOUND_HTML, SERVER_HEADER,
    };
    use crate::init_parser::{pack_ipv4, parse_init_script, parse_u32, InitAction};
    use crate::loadkeys_keymap::{map_token, name_to_byte, parse_line, KeymapScanner};
    use crate::shell_parse::{
        cd_parent_len, format_u32, get_param, join_path, match_passwd_entry, parse_i32, parse_uid,
        trim_cmd, CMD_CAP,
    };
    use crate::tcp_proto::{
        encode_tcp_segment, parse_tcp_segment, seq_ge, seq_gt, seq_le, seq_lt, verify_tcp_checksum,
        TcpConn, TcpHeader, TcpState, TCP_ACK, TCP_FIN, TCP_MSS, TCP_PSH, TCP_RST, TCP_SYN,
    };
    use crate::vfat_util::{decode_fat_date, decode_fat_time, fat_log2, lfn_short_checksum};

    const INIT_BS_FIXTURE: &[u8] = include_bytes!("../../../app/init/init.bs");
    const PASSWD_FIXTURE: &[u8] = include_bytes!("../../../app/shell/passwd");
    const LATIN1_FR_FIXTURE: &[u8] = include_bytes!("../../../app/keymaps/latin1.fr");
    const LATIN1_US_FIXTURE: &[u8] = include_bytes!("../../../app/keymaps/latin1.us");

    // -------------------------------------------------------------------------
    // Kernel: block_math
    // -------------------------------------------------------------------------

    #[test]
    fn block_math_zero_blk_size_returns_zeroed_counts() {
        assert_eq!(
            compute_block_offset_pure(7, 1024, 512, 0, 0),
            BlockOffsetPlan {
                block_offset: 7,
                byte_offset: 0,
                block_number: 0,
                last_byte_size: 0,
            }
        );
    }

    #[test]
    fn block_math_aligned_exact_blocks_and_tail() {
        assert_eq!(
            compute_block_offset_pure(2, 1024, 1536, 512, 9),
            BlockOffsetPlan {
                block_offset: 4,
                byte_offset: 0,
                block_number: 3,
                last_byte_size: 0,
            }
        );
        assert_eq!(
            compute_block_offset_pure(0, 512, 1200, 512, 9),
            BlockOffsetPlan {
                block_offset: 1,
                byte_offset: 0,
                block_number: 2,
                last_byte_size: 176,
            }
        );
    }

    #[test]
    fn block_math_unaligned_within_single_block() {
        assert_eq!(
            compute_block_offset_pure(5, 100, 200, 512, 9),
            BlockOffsetPlan {
                block_offset: 5,
                byte_offset: 100,
                block_number: 0,
                last_byte_size: 200,
            }
        );
    }

    #[test]
    fn block_math_unaligned_boundary_and_spanning_blocks() {
        // Exact fill to end of first partial block (412 == 512 - 100)
        assert_eq!(
            compute_block_offset_pure(1, 612, 412, 512, 9),
            BlockOffsetPlan {
                block_offset: 2,
                byte_offset: 100,
                block_number: 0,
                last_byte_size: 0,
            }
        );
        // Spanning 2 full trailing blocks plus partial tail (1500 - 412 = 1088 = 2*512 + 64)
        assert_eq!(
            compute_block_offset_pure(1, 100, 1500, 512, 9),
            BlockOffsetPlan {
                block_offset: 1,
                byte_offset: 100,
                block_number: 2,
                last_byte_size: 64,
            }
        );
    }

    // -------------------------------------------------------------------------
    // Kernel: net/cksum
    // -------------------------------------------------------------------------

    #[test]
    fn cksum_empty_and_odd_length() {
        assert_eq!(inet_cksum_slice(&[]), 0xffff);
        assert_eq!(inet_cksum_slice(&[0x12]), !0x0012u16);
    }

    #[test]
    fn cksum_rfc1071_ipv4_header_and_verify() {
        // Canonical RFC 1071-style IPv4 header with precomputed checksum 0xb861 (BE: b8 61)
        let pkt: [u8; 20] = [
            0x45, 0x00, 0x00, 0x73, 0x00, 0x00, 0x40, 0x00, 0x40, 0x11, 0xb8, 0x61, 0xc0, 0xa8,
            0x00, 0x01, 0xc0, 0xa8, 0x00, 0xc7,
        ];
        assert_eq!(inet_cksum_slice(&pkt), 0);

        let mut bad = pkt;
        bad[19] ^= 0x01;
        assert_ne!(inet_cksum_slice(&bad), 0);
    }

    #[test]
    fn cksum_carry_folding_and_icmp_echo() {
        assert_eq!(inet_cksum_slice(&[0xff, 0xff, 0x01, 0x00]), !0x0001u16);
        assert_eq!(inet_cksum_slice(&[0xff, 0xff, 0x00, 0x01]), !0x0100u16);

        let mut icmp = [0x08u8, 0x00, 0x00, 0x00, 0x12, 0x34, 0x00, 0x01, 0x41];
        let c = inet_cksum_slice(&icmp);
        let [lo, hi] = c.to_ne_bytes();
        icmp[2] = lo;
        icmp[3] = hi;
        assert_eq!(inet_cksum_slice(&icmp), 0);
    }

    // -------------------------------------------------------------------------
    // Kernel: fs/vfat_util
    // -------------------------------------------------------------------------

    #[test]
    fn vfat_log2_powers_of_two_and_invalid() {
        assert_eq!(fat_log2(0), -1);
        assert_eq!(fat_log2(1), 0);
        assert_eq!(fat_log2(2), 1);
        assert_eq!(fat_log2(512), 9);
        assert_eq!(fat_log2(4096), 12);
        assert_eq!(fat_log2(3), -1);
        assert_eq!(fat_log2(6), -1);
        assert_eq!(fat_log2(513), -1);
    }

    #[test]
    fn vfat_decode_time_fields() {
        assert_eq!(decode_fat_time(0), (0, 0, 0));
        // 13:45:28 -> (13 << 11) | (45 << 5) | (28 / 2)
        let encoded = (13u16 << 11) | (45u16 << 5) | 14u16;
        assert_eq!(decode_fat_time(encoded), (13, 45, 28));
        // Max: 23:59:60
        let max_t = (23u16 << 11) | (59u16 << 5) | 30u16;
        assert_eq!(decode_fat_time(max_t), (23, 59, 60));
    }

    #[test]
    fn vfat_decode_date_default_and_standard() {
        assert_eq!(decode_fat_date(0), (19, 2, 1981));
        // 2006-10-09 -> ((2006 - 1980) << 9) | (10 << 5) | 9
        let encoded = (26u16 << 9) | (10u16 << 5) | 9u16;
        assert_eq!(decode_fat_date(encoded), (9, 10, 2006));
    }

    #[test]
    fn vfat_lfn_short_checksum_values() {
        let init_bs = *b"INIT    BS ";
        let csum = lfn_short_checksum(&init_bs);
        let expected = init_bs
            .iter()
            .fold(0u8, |acc, &b| acc.rotate_right(1).wrapping_add(b));
        assert_eq!(csum, expected);
        assert_ne!(csum, lfn_short_checksum(b"INIT    CFG"));
        let expected_spaces = b"           "
            .iter()
            .fold(0u8, |acc, &b| acc.rotate_right(1).wrapping_add(b));
        assert_eq!(expected_spaces, 0xf7);
        assert_eq!(lfn_short_checksum(b"           "), expected_spaces);
        assert_eq!(lfn_short_checksum(&[0u8; 11]), 0);
    }

    // -------------------------------------------------------------------------
    // LibB: crypt
    // -------------------------------------------------------------------------

    #[test]
    fn libb_crypt_root_and_properties() {
        let mut empty = [];
        crypt_bytes(&mut empty);

        let mut root = *b"root";
        crypt_bytes(&mut root);
        assert_eq!(&root, b"eaFm");

        let mut alpha = *b"barbux_test";
        crypt_bytes(&mut alpha);
        assert!(alpha
            .iter()
            .all(|&b| matches!(b, b'a'..=b'z' | b'A'..=b'Z')));
        assert_ne!(&alpha[..4], b"eaFm");
    }

    #[test]
    fn libb_crypt_caps_at_16_and_high_bytes() {
        let mut buf = *b"0123456789abcdefKEEP_TAIL";
        crypt_bytes(&mut buf);
        assert_eq!(&buf[16..], b"KEEP_TAIL");
        assert!(buf[..16]
            .iter()
            .all(|&b| matches!(b, b'a'..=b'z' | b'A'..=b'Z')));

        let mut hi = [0x80u8, 0xff, 0xa5, 0x90];
        crypt_bytes(&mut hi);
        assert!(hi.iter().all(|&b| matches!(b, b'a'..=b'z' | b'A'..=b'Z')));
    }

    // -------------------------------------------------------------------------
    // bcurses: color_logic
    // -------------------------------------------------------------------------

    #[test]
    fn bcurses_color_table_lifecycle() {
        let mut tbl = ColorTable::new();
        assert!(!tbl.started);
        tbl.start();
        assert!(tbl.started);
        assert_eq!(tbl.pair_content(0), Some((COLOR_WHITE, COLOR_BLACK)));
        assert_eq!(tbl.color_pair(0), 0x07);
        assert_eq!(tbl.color_pair(-1), 0x07);
        assert_eq!(tbl.color_pair(256), 0x07);

        assert!(!tbl.init_pair(0, COLOR_RED, COLOR_BLUE));
        assert!(!tbl.init_pair(256, COLOR_RED, COLOR_BLUE));
        assert!(tbl.init_pair(1, COLOR_YELLOW, COLOR_BLUE));
        assert_eq!(tbl.pair_content(1), Some((COLOR_YELLOW, COLOR_BLUE)));
        assert_eq!(
            tbl.color_pair(1),
            (COLOR_YELLOW as u8) | ((COLOR_BLUE as u8) << 4)
        );
        assert_eq!(tbl.pair_content(-1), None);
        assert_eq!(tbl.pair_content(256), None);
    }

    #[test]
    fn bcurses_vga_mode_and_byte_sanitization() {
        assert_eq!(compute_vga_mode(0x2e, 0), 0x2e);
        assert_eq!(compute_vga_mode(0x2e, ATTR_INVIS), 0);
        assert_eq!(compute_vga_mode(0x2e, ATTR_REVERSE), 0xe2);
        assert_eq!(compute_vga_mode(0x07, ATTR_BLINK), 0x87);
        assert_eq!(compute_vga_mode(0x07, ATTR_BOLD), 0x0f);
        assert_eq!(
            compute_vga_mode(0x24, ATTR_REVERSE | ATTR_BLINK | ATTR_BOLD),
            0x42 | 0x80 | 0x08
        );

        assert_eq!(sanitize_console_byte(0), b' ');
        assert_eq!(sanitize_console_byte(b'\n'), b' ');
        assert_eq!(sanitize_console_byte(27), b' ');
        assert_eq!(sanitize_console_byte(127), b' ');
        assert_eq!(sanitize_console_byte(b'A'), b'A');
        assert_eq!(sanitize_console_byte(0xe9), 0xe9);
    }

    // -------------------------------------------------------------------------
    // App: calc_parser
    // -------------------------------------------------------------------------

    #[test]
    fn calc_arithmetic_precedence_and_parens() {
        assert_eq!(eval_line(b"2 + 3 * 4"), Ok(14));
        assert_eq!(eval_line(b"(2 + 3) * 4"), Ok(20));
        assert_eq!(eval_line(b"  100 - 45 / 5 + 1  "), Ok(92));
        assert_eq!(eval_line(b"+5 + -3"), Ok(2));
        assert_eq!(eval_line(b"--7"), Ok(7));
        assert_eq!(eval_line(b"-(3 + 4) * 2"), Ok(-14));
    }

    #[test]
    fn calc_powers_and_errors() {
        assert_eq!(eval_line(b"2^10"), Ok(1024));
        assert_eq!(eval_line(b"5^0"), Ok(1));
        assert_eq!(eval_line(b"(-2)^3"), Ok(-8));

        assert_eq!(eval_line(b"1 / 0"), Err(CalcErr::DivZero));
        assert_eq!(eval_line(b"9 / (3 - 3)"), Err(CalcErr::DivZero));
        assert_eq!(eval_line(b"2 ^ -1"), Err(CalcErr::NegExp));
        assert_eq!(eval_line(b"2 ^ (1 - 4)"), Err(CalcErr::NegExp));

        assert_eq!(eval_line(b""), Err(CalcErr::Syntax));
        assert_eq!(eval_line(b"(1 + 2"), Err(CalcErr::Syntax));
        assert_eq!(eval_line(b"1 + 2)"), Err(CalcErr::Syntax));
        assert_eq!(eval_line(b"1 + * 2"), Err(CalcErr::Syntax));
        assert_eq!(eval_line(b"10 abc"), Err(CalcErr::Syntax));
    }

    // -------------------------------------------------------------------------
    // App: init_parser
    // -------------------------------------------------------------------------

    #[test]
    fn init_primitives_and_comments() {
        assert_eq!(parse_u32(b""), None);
        assert_eq!(parse_u32(b"12a"), None);
        assert_eq!(parse_u32(b"0"), Some(0));
        assert_eq!(parse_u32(b"429"), Some(429));
        assert_eq!(pack_ipv4([127, 0, 0, 1]), 0x0100_007f);
        assert_eq!(pack_ipv4([10, 0, 2, 15]), 0x0f02_000a);
    }

    #[test]
    fn init_deferred_console_zero_exec_and_unknown_section() {
        let script = b"
# leading comment
begin
section bogus { }
section console {
    nb = 3;
}
section network {
    subsection eth0 {
        module = ne2k;
        id = 1;
        ip = 10.0.2.15;
    }
}
section mount {
    subsection devfs {
        path = /dev;
    }
}
section exec {
    subsection s0 {
        path = /floppy/login;
        console = 0;
    }
    subsection s1 {
        path = /floppy/keys;
        console = 1;
    }
    subsection empty_path {
        console = 2;
    }
}
end
";
        let mut seen = [None; 16];
        let mut count = 0usize;
        parse_init_script(script, |act| {
            if count < seen.len() {
                seen[count] = Some(act);
                count += 1;
            }
        });

        assert_eq!(count, 7);
        assert_eq!(seen[0], Some(InitAction::UnknownSection(b"bogus")));
        assert_eq!(seen[1], Some(InitAction::ConsoleCreate));
        assert_eq!(seen[2], Some(InitAction::ConsoleCreate));
        assert_eq!(
            seen[3],
            Some(InitAction::AddIp {
                sub: b"eth0",
                dev: Some(b"ne2k"),
                id: 1,
                ip_packed: pack_ipv4([10, 0, 2, 15]),
                octets: [10, 0, 2, 15],
            })
        );
        assert_eq!(
            seen[4],
            Some(InitAction::Mount {
                fs: b"devfs",
                module: None,
                path: Some(b"/dev"),
                option: None,
            })
        );
        // console != 0 runs first, deferred console == 0 runs at section close
        assert_eq!(
            seen[5],
            Some(InitAction::Exec {
                path: b"/floppy/keys",
                console: 1,
            })
        );
        assert_eq!(
            seen[6],
            Some(InitAction::Exec {
                path: b"/floppy/login",
                console: 0,
            })
        );
    }

    #[test]
    fn init_real_repo_init_bs_fixture() {
        let mut consoles = 0usize;
        let mut ips = [InitAction::ConsoleCreate; 4];
        let mut net_ips = 0usize;
        let mut mounts = 0usize;
        let mut execs = [(&[][..], -1i32); 16];
        let mut exec_count = 0usize;
        let mut unknowns = 0usize;

        parse_init_script(INIT_BS_FIXTURE, |act| match act {
            InitAction::ConsoleCreate => consoles += 1,
            a @ InitAction::AddIp { .. } => {
                if net_ips < ips.len() {
                    ips[net_ips] = a;
                }
                net_ips += 1;
            }
            InitAction::Mount { fs, module, path, option } => {
                assert_eq!(fs, b"devfs");
                assert_eq!(module, None);
                assert_eq!(path, Some(b"/devfs".as_slice()));
                assert_eq!(option, None);
                mounts += 1;
            }
            InitAction::Exec { path, console } => {
                if exec_count < execs.len() {
                    execs[exec_count] = (path, console);
                    exec_count += 1;
                }
            }
            InitAction::UnknownSection(_) => unknowns += 1,
        });

        assert_eq!(unknowns, 0);
        // Real init.bs configures nb = 1 -> zero additional console_create calls
        assert_eq!(consoles, 0);
        assert_eq!(net_ips, 2);
        assert_eq!(
            ips[0],
            InitAction::AddIp {
                sub: b"eth0",
                dev: Some(b"ne2k"),
                id: 0,
                ip_packed: pack_ipv4([192, 168, 16, 11]),
                octets: [192, 168, 16, 11],
            }
        );
        assert_eq!(
            ips[1],
            InitAction::AddIp {
                sub: b"local",
                dev: Some(b"lo"),
                id: 0,
                ip_packed: pack_ipv4([127, 0, 0, 1]),
                octets: [127, 0, 0, 1],
            }
        );
        assert_eq!(mounts, 1);
        assert_eq!(exec_count, 1);
        assert_eq!(execs[0], (b"/floppy/login".as_slice(), 0));
    }

    #[test]
    fn init_mount_with_module_and_option_and_console_sub() {
        let script = b"
begin
section mount {
    subsection floppy {
        path = /floppy;
        module = /devfs/fd0;
        option = standard;
    }
}
section console {
    nb = 2;
    subsection unused { foo = bar; }
}
end
";
        let mut seen = [InitAction::ConsoleCreate; 4];
        let mut n = 0usize;
        parse_init_script(script, |a| {
            if n < seen.len() {
                seen[n] = a;
            }
            n += 1;
        });
        assert_eq!(n, 2);
        assert_eq!(
            seen[0],
            InitAction::Mount {
                fs: b"floppy",
                module: Some(b"/devfs/fd0"),
                path: Some(b"/floppy"),
                option: Some(b"standard"),
            }
        );
        assert_eq!(seen[1], InitAction::ConsoleCreate);
    }

    // -------------------------------------------------------------------------
    // App: loadkeys_keymap
    // -------------------------------------------------------------------------

    #[test]
    fn loadkeys_name_to_byte_and_map_token() {
        let cases: &[(&[u8], u8)] = &[
            (b"Escape", 0),
            (b"dead_", 0),
            (b"Control", 0),
            (b"twosuperior", 0),
            (b"Shift", 0),
            (b"Alt", 0),
            (b"Caps_Lock", 0),
            (b"Tab", b'\t'),
            (b"Return", b'\n'),
            (b"Delete", 127),
            (b"space", b' '),
            (b"ampersand", b'&'),
            (b"eacute", 0xe9),
            (b"quotedbl", b'"'),
            (b"apostrophe", b'\''),
            (b"parenleft", b'('),
            (b"minus", b'-'),
            (b"egrave", 0xe8),
            (b"underscore", b'_'),
            (b"ccedilla", 0xe7),
            (b"agrave", 0xe0),
            (b"parenright", b')'),
            (b"equal", b'='),
            (b"dollar", b'$'),
            (b"ugrave", 0xf9),
            (b"asterisk", b'*'),
            (b"comma", b','),
            (b"semicolon", b';'),
            (b"colon", b':'),
            (b"exclam", b'!'),
            (b"less", b'<'),
            (b"one", b'1'),
            (b"two", b'2'),
            (b"three", b'3'),
            (b"four", b'4'),
            (b"five", b'5'),
            (b"six", b'6'),
            (b"seven", b'7'),
            (b"eight", b'8'),
            (b"nine", b'9'),
            (b"zero", b'0'),
            (b"degree", 0xb0),
            (b"plus", b'+'),
            (b"sterling", 0xa3),
            (b"percent", b'%'),
            (b"mu", 0xb5),
            (b"question", b'?'),
            (b"period", b'.'),
            (b"slash", b'/'),
            (b"section", 0xa7),
            (b"greater", b'>'),
            (b"numbersign", b'#'),
            (b"braceleft", b'{'),
            (b"bracketleft", b'['),
            (b"bar", b'|'),
            (b"backslash", b'\\'),
            (b"at", b'@'),
            (b"bracketright", b']'),
            (b"braceright", b'}'),
            (b"currency", 0xa4),
        ];
        for &(tok, expected) in cases {
            assert_eq!(name_to_byte(tok), Some(expected));
        }
        assert_eq!(name_to_byte(b"NoSuchKey"), None);

        let mut dst = 0x42u8;
        map_token(b"q", &mut dst);
        assert_eq!(dst, b'q');
        map_token(b"asterisk", &mut dst);
        assert_eq!(dst, b'*');
        map_token(b"UnknownLongSymbol", &mut dst);
        assert_eq!(dst, b'*');
    }

    #[test]
    fn loadkeys_parse_line_and_eof() {
        let mut min = [0u8; 128];
        let mut maj = [0u8; 128];
        let mut altg = [0u8; 128];

        assert!(parse_line(b"# comment line", &mut min, &mut maj, &mut altg));
        assert!(parse_line(b"   \r", &mut min, &mut maj, &mut altg));
        assert!(parse_line(b"keycode", &mut min, &mut maj, &mut altg));
        assert!(parse_line(
            b"keycode 16 = a A bracketleft\r",
            &mut min,
            &mut maj,
            &mut altg
        ));
        assert_eq!(min[16], b'a');
        assert_eq!(maj[16], b'A');
        assert_eq!(altg[16], b'[');

        // Inline `code=tok` parses `min[30]` directly; next token acts as filler before `maj`
        assert!(parse_line(b"keycode 30=q _ Q", &mut min, &mut maj, &mut altg));
        assert_eq!(min[30], b'q');
        assert_eq!(maj[30], b'Q');

        // Out-of-bounds keycode safely ignored
        assert!(parse_line(b"keycode 200 = z Z", &mut min, &mut maj, &mut altg));

        // EOF stops scanning
        assert!(!parse_line(b"EOF", &mut min, &mut maj, &mut altg));
    }

    #[test]
    fn loadkeys_scanner_chunking_and_real_keymaps() {
        fn scan_all(data: &[u8], chunk_size: usize) -> ([u8; 128], [u8; 128], [u8; 128]) {
            let mut min = [0u8; 128];
            let mut maj = [0u8; 128];
            let mut altg = [0u8; 128];
            let mut sc = KeymapScanner::new();
            let mut cont = true;
            for chunk in data.chunks(chunk_size) {
                if !sc.feed(chunk, &mut min, &mut maj, &mut altg) {
                    cont = false;
                    break;
                }
            }
            if cont {
                sc.finish(&mut min, &mut maj, &mut altg);
            }
            (min, maj, altg)
        }

        let fr_whole = scan_all(LATIN1_FR_FIXTURE, LATIN1_FR_FIXTURE.len());
        let fr_chunked = scan_all(LATIN1_FR_FIXTURE, 7);
        assert_eq!(fr_whole, fr_chunked);
        // Keycode 16 on AZERTY is 'a'/'A'
        assert_eq!(fr_whole.0[16], b'a');
        assert_eq!(fr_whole.1[16], b'A');
        // Keycode 16 on QWERTY US is 'q'/'Q'
        let us_whole = scan_all(LATIN1_US_FIXTURE, 13);
        assert_eq!(us_whole.0[16], b'q');
        assert_eq!(us_whole.1[16], b'Q');

        // Trailing line without newline handled by finish()
        let tail = scan_all(b"keycode 2 = one", 5);
        assert_eq!(tail.0[2], b'1');
    }

    // -------------------------------------------------------------------------
    // App: shell_parse
    // -------------------------------------------------------------------------

    #[test]
    fn shell_get_param_and_trim_cmd() {
        let mut out = [0u8; CMD_CAP];
        let len = trim_cmd(b"   ls    /floppy   data  \0ignored", &mut out);
        assert_eq!(&out[..len], b"ls /floppy data");
        assert_eq!(out[len], 0);
        assert_eq!(get_param(&out[..len], 0), Some(b"ls".as_slice()));
        assert_eq!(get_param(&out[..len], 1), Some(b"/floppy".as_slice()));
        assert_eq!(get_param(&out[..len], 2), Some(b"data".as_slice()));
        assert_eq!(get_param(&out[..len], 3), None);
    }

    #[test]
    fn shell_numbers_paths_and_cd_parent() {
        assert_eq!(parse_i32(b""), None);
        assert_eq!(parse_i32(b"-"), None);
        assert_eq!(parse_i32(b"12x"), None);
        assert_eq!(parse_i32(b"42"), Some(42));
        assert_eq!(parse_i32(b"-17"), Some(-17));

        assert_eq!(parse_uid(b""), None);
        assert_eq!(parse_uid(b"-1"), None);
        assert_eq!(parse_uid(b"0"), Some(0));
        assert_eq!(parse_uid(b"1000"), Some(1000));

        let mut ubuf = [0u8; 24];
        let n0 = format_u32(0, &mut ubuf);
        assert_eq!(&ubuf[..n0], b"0");
        let n1 = format_u32(1_474_560, &mut ubuf);
        assert_eq!(&ubuf[..n1], b"1474560");

        let mut pbuf = [0u8; 255];
        let l1 = join_path(b"/floppy", b"/etc/init.bs", &mut pbuf);
        assert_eq!(&pbuf[..l1], b"/etc/init.bs");
        let l2 = join_path(b"/", b"floppy", &mut pbuf);
        assert_eq!(&pbuf[..l2], b"/floppy");
        let l3 = join_path(b"/floppy", b"passwd", &mut pbuf);
        assert_eq!(&pbuf[..l3], b"/floppy/passwd");
        let l4 = join_path(b"", b"rel", &mut pbuf);
        assert_eq!(&pbuf[..l4], b"/rel");

        assert_eq!(cd_parent_len(b"/", 1), 1);
        assert_eq!(cd_parent_len(b"/floppy", 7), 1);
        assert_eq!(cd_parent_len(b"/floppy/data2", 13), 7);
    }

    #[test]
    fn shell_passwd_match_with_real_fixture() {
        let mut root_pw = *b"root";
        crypt_bytes(&mut root_pw);
        assert_eq!(match_passwd_entry(PASSWD_FIXTURE, b"root", &root_pw), Some(0));
        assert_eq!(match_passwd_entry(PASSWD_FIXTURE, b"root", b"wrong"), None);
        assert_eq!(match_passwd_entry(PASSWD_FIXTURE, b"user", b"NaDe"), Some(1));
        assert_eq!(match_passwd_entry(PASSWD_FIXTURE, b"nobody", &root_pw), None);
        assert_eq!(
            match_passwd_entry(b"\nmalformed\r\nroot:eaFm:bad\r\nroot:eaFm:0\r\n", b"root", b"eaFm"),
            Some(0)
        );
    }

    // -------------------------------------------------------------------------
    // App: bed_layout
    // -------------------------------------------------------------------------

    #[test]
    fn bed_visual_columns_and_tabstops() {
        assert_eq!(advance_vis_col(0, b'a'), 1);
        assert_eq!(advance_vis_col(0, b'\t'), 8);
        assert_eq!(advance_vis_col(3, b'\t'), 8);
        assert_eq!(advance_vis_col(8, b'\t'), 16);

        assert_eq!(visual_col_at(b"\tab", 3, 0), 10);
        assert_eq!(visual_col_at(b"a\tb", 3, 2), 9);

        assert_eq!(fit_byte_end(b"", 0, 10), 0);
        assert_eq!(fit_byte_end(b"abcdef", 0, 4), 4);
        assert_eq!(fit_byte_end(b"\tabc", 0, 4), 1);
        assert_eq!(fit_byte_end(b"a\tbc", 0, 4), 1);
    }

    #[test]
    fn bed_find_subslice_and_status_commands() {
        assert_eq!(find_subslice(b"Chapter 1: Intro", b""), None);
        assert_eq!(find_subslice(b"hi", b"longer"), None);
        assert_eq!(find_subslice(b"Chapter 1: Intro", b"Chapter"), Some(0));
        assert_eq!(find_subslice(b"Chapter 1: Intro", b"Intro"), Some(11));
        assert_eq!(find_subslice(b"Chapter 1: Intro", b"Missing"), None);

        assert_eq!(
            parse_status_cmd(b":o   /floppy/data2/example"),
            StatusCmd::Open(b"/floppy/data2/example")
        );
        assert_eq!(parse_status_cmd(b":wo"), StatusCmd::OpenCompatError);
        assert_eq!(parse_status_cmd(b":x"), StatusCmd::Unknown(b'x'));
        assert_eq!(
            parse_status_cmd(b":wq!"),
            StatusCmd::Flags {
                quit: true,
                write: true,
                force: true,
            }
        );
        assert_eq!(
            parse_status_cmd(b":q"),
            StatusCmd::Flags {
                quit: true,
                write: false,
                force: false,
            }
        );
    }

    // -------------------------------------------------------------------------
    // Kernel: net/tcp_proto
    // -------------------------------------------------------------------------

    #[test]
    fn tcp_proto_seq_wrapping() {
        assert!(seq_lt(0xffff_fffe, 2));
        assert!(seq_le(0xffff_fffe, 2));
        assert!(seq_le(2, 2));
        assert!(seq_gt(2, 0xffff_fffe));
        assert!(seq_ge(2, 0xffff_fffe));
        assert!(seq_ge(0xffff_fffe, 0xffff_fffe));
        assert!(!seq_lt(2, 0xffff_fffe));
    }

    #[test]
    fn tcp_proto_checksum_encode_parse_and_validation() {
        assert_eq!(parse_tcp_segment(&[0; 19]), None);
        let mut bad_off = [0u8; 20];
        bad_off[12] = 0x40; // data_offset = 4 < 5
        assert_eq!(parse_tcp_segment(&bad_off), None);
        bad_off[12] = 0x60; // data_offset = 6 -> 24 > 20
        assert_eq!(parse_tcp_segment(&bad_off), None);

        let src = [192, 168, 16, 11];
        let dst = [192, 168, 16, 8];
        let hdr = TcpHeader {
            src_port: 5557,
            dst_port: 41000,
            seq: 0x1234_5678,
            ack: 0x9abc_def0,
            data_offset: 6,
            flags: TCP_SYN | TCP_ACK,
            window: 8192,
            checksum: 0,
            urgent_ptr: 0,
        };
        let payload = b"hello"; // odd payload length exercises trailing byte sum
        let mut out = [0u8; 64];
        assert_eq!(
            encode_tcp_segment(src, dst, &hdr, Some(TCP_MSS), payload, &mut out[..10]),
            None
        );

        let n = encode_tcp_segment(src, dst, &hdr, Some(TCP_MSS), payload, &mut out).unwrap();
        assert_eq!(n, 24 + 5);
        assert!(verify_tcp_checksum(src, dst, &out[..n]));

        let (parsed, parsed_payload) = parse_tcp_segment(&out[..n]).unwrap();
        assert_eq!(parsed.src_port, 5557);
        assert_eq!(parsed.dst_port, 41000);
        assert_eq!(parsed.seq, 0x1234_5678);
        assert_eq!(parsed.ack, 0x9abc_def0);
        assert_eq!(parsed.data_offset, 6);
        assert_eq!(parsed.flags, TCP_SYN | TCP_ACK);
        assert_eq!(parsed.window, 8192);
        assert_eq!(parsed_payload, payload);

        let mut corrupt = out;
        corrupt[n - 1] ^= 0x01;
        assert!(!verify_tcp_checksum(src, dst, &corrupt[..n]));
    }

    #[test]
    fn tcp_proto_passive_and_active_handshakes() {
        // Passive handshake (SynReceived -> Established + piggybacked payload)
        let mut passive = TcpConn::new(TcpState::SynReceived);
        passive.snd_una = 1000;
        passive.snd_nxt = 1001;
        passive.rcv_nxt = 501;

        let dup_syn = TcpHeader {
            src_port: 40000,
            dst_port: 5557,
            seq: 500,
            ack: 0,
            data_offset: 5,
            flags: TCP_SYN,
            window: 4096,
            checksum: 0,
            urgent_ptr: 0,
        };
        let r_dup = passive.on_segment(&dup_syn, 0, 8192);
        assert!(r_dup.send_syn_ack);
        assert_eq!(passive.state, TcpState::SynReceived);

        let mut bad_ack = dup_syn;
        bad_ack.flags = TCP_ACK;
        bad_ack.ack = 9999;
        let mut copy = passive;
        assert!(copy.on_segment(&bad_ack, 0, 8192).send_rst);

        let ack3 = TcpHeader {
            src_port: 40000,
            dst_port: 5557,
            seq: 501,
            ack: 1001,
            data_offset: 5,
            flags: TCP_ACK | TCP_PSH,
            window: 16384,
            checksum: 0,
            urgent_ptr: 0,
        };
        let r_est = passive.on_segment(&ack3, 4, 8192);
        assert!(r_est.became_established);
        assert!(r_est.ack_advanced);
        assert!(r_est.send_ack);
        assert_eq!(r_est.accept_offset, 0);
        assert_eq!(r_est.accept_len, 4);
        assert_eq!(passive.state, TcpState::Established);
        assert_eq!(passive.rcv_nxt, 505);

        // Active handshake (SynSent -> Established)
        let mut active = TcpConn::new(TcpState::SynSent);
        active.snd_una = 2000;
        active.snd_nxt = 2001;
        let syn_ack = TcpHeader {
            src_port: 5557,
            dst_port: 50000,
            seq: 7000,
            ack: 2001,
            data_offset: 5,
            flags: TCP_SYN | TCP_ACK,
            window: 4096,
            checksum: 0,
            urgent_ptr: 0,
        };
        let r_act = active.on_segment(&syn_ack, 0, 8192);
        assert!(r_act.became_established);
        assert!(r_act.send_ack);
        assert_eq!(active.state, TcpState::Established);
        assert_eq!(active.rcv_nxt, 7001);
        assert_eq!(active.snd_una, 2001);
    }

    #[test]
    fn tcp_proto_payload_overlap_window_fin_and_rst() {
        let mut conn = TcpConn::new(TcpState::Established);
        conn.snd_una = 100;
        conn.snd_nxt = 100;
        conn.snd_wnd = 4096;
        conn.rcv_nxt = 200;

        let make_hdr = |seq: u32, ack: u32, flags: u8| TcpHeader {
            src_port: 40000,
            dst_port: 5557,
            seq,
            ack,
            data_offset: 5,
            flags,
            window: 4096,
            checksum: 0,
            urgent_ptr: 0,
        };

        // Clamped by small receive window (6 bytes out of 10)
        let r1 = conn.on_segment(&make_hdr(200, 100, TCP_ACK), 10, 6);
        assert_eq!(r1.accept_offset, 0);
        assert_eq!(r1.accept_len, 6);
        assert_eq!(conn.rcv_nxt, 206);

        // Overlapping retransmit carrying seq 200..210: skips first 6 bytes
        let r2 = conn.on_segment(&make_hdr(200, 100, TCP_ACK | TCP_FIN), 10, 100);
        assert_eq!(r2.accept_offset, 6);
        assert_eq!(r2.accept_len, 4);
        assert!(r2.peer_closed);
        assert!(conn.peer_eof);
        assert_eq!(conn.state, TcpState::CloseWait);
        assert_eq!(conn.rcv_nxt, 211);

        // Out-of-order and duplicate ACK after CloseWait still trigger ACK
        let r_dup = conn.on_segment(&make_hdr(200, 100, TCP_ACK), 4, 100);
        assert!(r_dup.send_ack);
        assert_eq!(r_dup.accept_len, 0);

        // LastAck transitions to Closed when FIN ACKed
        conn.state = TcpState::LastAck;
        conn.snd_nxt = 101;
        let _ = conn.on_segment(&make_hdr(211, 101, TCP_ACK), 0, 100);
        assert_eq!(conn.state, TcpState::Closed);
        assert!(conn.on_segment(&make_hdr(211, 101, TCP_ACK), 0, 100).send_rst);

        // FinWait1 -> FinWait2 -> Closed
        let mut active = TcpConn::new(TcpState::FinWait1);
        active.snd_una = 300;
        active.snd_nxt = 301;
        active.rcv_nxt = 400;
        let _ = active.on_segment(&make_hdr(400, 301, TCP_ACK), 0, 100);
        assert_eq!(active.state, TcpState::FinWait2);
        let r_fin2 = active.on_segment(&make_hdr(400, 301, TCP_ACK | TCP_FIN), 0, 100);
        assert!(r_fin2.send_ack);
        assert_eq!(active.state, TcpState::Closed);

        // RST transitions directly to Reset
        let mut rst_conn = TcpConn::new(TcpState::Established);
        let r_rst = rst_conn.on_segment(&make_hdr(1, 1, TCP_RST), 0, 100);
        assert!(r_rst.peer_closed);
        assert_eq!(rst_conn.state, TcpState::Reset);
    }

    // -------------------------------------------------------------------------
    // App: httpd_http
    // -------------------------------------------------------------------------

    #[test]
    fn httpd_find_header_end_and_html_constants() {
        assert_eq!(find_header_end(b""), None);
        assert_eq!(find_header_end(b"GET / HTTP/1.1\r\nHost: x\r\n"), None);
        assert_eq!(find_header_end(b"GET / HTTP/1.1\r\n\r\nbody"), Some(18));
        assert_eq!(find_header_end(b"GET / HTTP/1.0\n\nbody"), Some(16));
        assert_eq!(find_header_end(b"A\n\nB\r\n\r\n"), Some(3));
        assert_eq!(find_header_end(b"A\r\n\r\nB\n\n"), Some(5));

        for html in [NOT_FOUND_HTML, METHOD_NOT_ALLOWED_HTML, BAD_REQUEST_HTML] {
            let s = core::str::from_utf8(html).unwrap();
            assert!(s.contains("Barbux"));
        }
    }

    #[test]
    fn httpd_parse_request_line_valid_and_malformed() {
        assert_eq!(
            parse_request_line(b"GET / HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n"),
            Some(HttpRequest {
                method: HttpMethod::Get,
                path: b"/",
            })
        );
        assert_eq!(
            parse_request_line(b"HEAD /index.html?v=2&ok=1 HTTP/1.0\n\n"),
            Some(HttpRequest {
                method: HttpMethod::Head,
                path: b"/index.html",
            })
        );
        assert_eq!(
            parse_request_line(b"GET /docs#top HTTP/1.1\r\n"),
            Some(HttpRequest {
                method: HttpMethod::Get,
                path: b"/docs",
            })
        );
        assert_eq!(
            parse_request_line(b"POST /submit HTTP/1.1\r\n"),
            Some(HttpRequest {
                method: HttpMethod::Other,
                path: b"/submit",
            })
        );

        assert_eq!(parse_request_line(b""), None);
        assert_eq!(parse_request_line(b"GET /\r\n"), None);
        assert_eq!(parse_request_line(b" / HTTP/1.1\r\n"), None);
        assert_eq!(parse_request_line(b"G\x01T / HTTP/1.1\r\n"), None);
        assert_eq!(parse_request_line(b"GET  HTTP/1.1\r\n"), None);
        assert_eq!(parse_request_line(b"GET / HTTP/\r\n"), None);
        assert_eq!(parse_request_line(b"GET / BAD/1.1\r\n"), None);
        assert_eq!(parse_request_line(b"GET / HTTP/1.1 extra\r\n"), None);
        assert_eq!(parse_request_line(b"GET index.html HTTP/1.1\r\n"), None);
        assert_eq!(parse_request_line(b"GET ?q=1 HTTP/1.1\r\n"), None);
    }

    #[test]
    fn httpd_route_and_format_response_headers() {
        assert_eq!(HttpMethod::Get.as_str(), "GET");
        assert_eq!(HttpMethod::Head.as_str(), "HEAD");
        assert_eq!(HttpMethod::Other.as_str(), "OTHER");

        assert_eq!(
            route_request(None),
            HttpResponsePlan {
                status: HttpStatus::BadRequest400,
                body: RouteBody::BadRequestHtml,
                send_body: true,
            }
        );
        assert_eq!(
            route_request(Some(HttpRequest {
                method: HttpMethod::Other,
                path: b"/",
            })),
            HttpResponsePlan {
                status: HttpStatus::MethodNotAllowed405,
                body: RouteBody::MethodNotAllowedHtml,
                send_body: true,
            }
        );
        assert_eq!(
            route_request(Some(HttpRequest {
                method: HttpMethod::Get,
                path: b"/",
            })),
            HttpResponsePlan {
                status: HttpStatus::Ok200,
                body: RouteBody::IndexHtml,
                send_body: true,
            }
        );
        assert_eq!(
            route_request(Some(HttpRequest {
                method: HttpMethod::Head,
                path: b"/index.html",
            })),
            HttpResponsePlan {
                status: HttpStatus::Ok200,
                body: RouteBody::IndexHtml,
                send_body: false,
            }
        );
        assert_eq!(
            route_request(Some(HttpRequest {
                method: HttpMethod::Get,
                path: b"/missing",
            })),
            HttpResponsePlan {
                status: HttpStatus::NotFound404,
                body: RouteBody::NotFoundHtml,
                send_body: true,
            }
        );
        assert_eq!(
            route_request(Some(HttpRequest {
                method: HttpMethod::Head,
                path: b"/missing",
            })),
            HttpResponsePlan {
                status: HttpStatus::NotFound404,
                body: RouteBody::NotFoundHtml,
                send_body: false,
            }
        );

        let mut buf = [0u8; 320];
        let n_ok = format_response_headers(HttpStatus::Ok200, CONTENT_TYPE_HTML, 4567, &mut buf)
            .unwrap();
        let ok_str = core::str::from_utf8(&buf[..n_ok]).unwrap();
        assert_eq!(
            ok_str,
            "HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: 4567\r\nServer: Barbux-httpd/0.1 (i486; Rust)\r\nConnection: close\r\n\r\n"
        );
        assert!(ok_str.contains(SERVER_HEADER));

        let n_405 =
            format_response_headers(HttpStatus::MethodNotAllowed405, CONTENT_TYPE_HTML, 0, &mut buf)
                .unwrap();
        let s_405 = core::str::from_utf8(&buf[..n_405]).unwrap();
        assert!(s_405.starts_with("HTTP/1.0 405 Method Not Allowed\r\n"));
        assert!(s_405.contains("\r\nContent-Length: 0\r\n"));
        assert!(s_405.contains("\r\nAllow: GET, HEAD\r\n"));

        let n_404 =
            format_response_headers(HttpStatus::NotFound404, CONTENT_TYPE_HTML, 9, &mut buf).unwrap();
        assert!(core::str::from_utf8(&buf[..n_404])
            .unwrap()
            .starts_with("HTTP/1.0 404 Not Found\r\n"));

        let n_400 =
            format_response_headers(HttpStatus::BadRequest400, CONTENT_TYPE_HTML, 9, &mut buf)
                .unwrap();
        assert!(core::str::from_utf8(&buf[..n_400])
            .unwrap()
            .starts_with("HTTP/1.0 400 Bad Request\r\n"));

        // Truncated buffer returns None cleanly across all write sites
        for cap in [0, 8, 12, 30, 80, n_ok - 1] {
            assert_eq!(
                format_response_headers(HttpStatus::Ok200, CONTENT_TYPE_HTML, 4567, &mut buf[..cap]),
                None
            );
        }
    }
}
