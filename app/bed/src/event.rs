use barbux_bcurses::{
    beep, curs_set, getch, lines, move_cur, KEY_BACKSPACE, KEY_DOWN, KEY_ENTER, KEY_NPAGE,
    KEY_PPAGE, KEY_UP,
};

use crate::file::BedFile;
use crate::print::clear_scr;
use crate::sl::StatusLine;

#[derive(Copy, Clone, PartialEq, Eq)]
enum Mode {
    Normal,
    StatusLine,
    Search,
}

fn draw_file_status(sl: &mut StatusLine, current: &Option<BedFile>) {
    sl.draw();
    if let Some(f) = current {
        sl.left_fmt(format_args!(
            "{} {}/{}",
            f.name_str(),
            f.cur_1based(),
            f.nbli()
        ));
    }
}

fn handle_status_cmd(
    cmd: &[u8],
    sl: &mut StatusLine,
    current: &mut Option<BedFile>,
    cur_pos: &mut usize,
) -> bool {
    let mut quit = false;
    let mut do_write = false;
    let mut force = false;
    let mut junk: Option<u8> = None;

    let mut i = 0usize;
    while i < cmd.len() {
        match cmd[i] {
            b':' => {}
            b'q' => quit = true,
            b'w' => do_write = true,
            b'!' => force = true,
            b'o' => {
                if i != 1 {
                    sl.draw();
                    sl.left_str("o option is only compatible with itself, not with other options");
                    return false;
                }
                i += 1;
                while i < cmd.len() && cmd[i] == b' ' {
                    i += 1;
                }
                let path = &cmd[i..];
                if let Some(opened) = BedFile::open(path) {
                    *current = Some(opened);
                    clear_scr();
                    if let Some(f) = current.as_ref() {
                        *cur_pos = f.aff_file();
                        sl.draw();
                        sl.left_fmt(format_args!(
                            "{} {}/{}",
                            f.name_str(),
                            f.cur_1based(),
                            f.nbli()
                        ));
                    }
                } else {
                    sl.draw();
                    let pstr = core::str::from_utf8(path).unwrap_or("?");
                    sl.left_fmt(format_args!("Can't open {}", pstr));
                }
                return false;
            }
            other => {
                if junk.is_none() {
                    junk = Some(other);
                }
            }
        }
        i += 1;
    }

    if let Some(ch) = junk {
        sl.draw();
        sl.left_fmt(format_args!("unknown meaning of {}", ch as char));
        return false;
    }

    let modified = current.as_ref().map(|f| f.is_modified()).unwrap_or(false);
    if !force && quit && !do_write && modified {
        sl.draw();
        sl.left_str("file modified, use ! to quit without saving");
        return false;
    }
    if do_write && modified {
        if let Some(f) = current.as_mut() {
            f.write_file();
        }
    }
    let still_modified = current.as_ref().map(|f| f.is_modified()).unwrap_or(false);
    quit && (!still_modified || force)
}

pub fn event_loop(sl: &mut StatusLine) {
    let mut current: Option<BedFile> = None;
    let mut current_pos = 0usize;
    let mut mode = Mode::Normal;

    let mut sl_buf = [0u8; 80];
    let mut sl_len = 0usize;

    let mut sch_buf = [0u8; 80];
    let mut sch_len = 0usize;

    curs_set(1);

    loop {
        let c = getch();
        if c == 0 {
            break;
        }

        match mode {
            Mode::StatusLine => {
                if c == 27 {
                    sl_len = 0;
                    draw_file_status(sl, &current);
                    mode = Mode::Normal;
                } else if c == KEY_ENTER || c == 10 {
                    sl.draw();
                    let s = core::str::from_utf8(&sl_buf[..sl_len]).unwrap_or("");
                    sl.left_str(s);
                    let should_quit =
                        handle_status_cmd(&sl_buf[..sl_len], sl, &mut current, &mut current_pos);
                    sl_len = 0;
                    mode = Mode::Normal;
                    if should_quit {
                        break;
                    }
                } else if c == KEY_BACKSPACE || c == 127 || c == 8 {
                    if sl_len > 1 {
                        sl_len -= 1;
                        sl.draw();
                        let s = core::str::from_utf8(&sl_buf[..sl_len]).unwrap_or("");
                        sl.left_str(s);
                    } else if sl_len == 1 {
                        sl_len = 0;
                        draw_file_status(sl, &current);
                        mode = Mode::Normal;
                    } else {
                        beep();
                    }
                } else if (32..=126).contains(&c) {
                    if sl_len < sl_buf.len() - 1 {
                        sl_buf[sl_len] = c as u8;
                        sl_len += 1;
                    }
                    sl.draw();
                    let s = core::str::from_utf8(&sl_buf[..sl_len]).unwrap_or("");
                    sl.left_str(s);
                }
            }
            Mode::Search => {
                if c == 27 {
                    sch_len = 0;
                    draw_file_status(sl, &current);
                    mode = Mode::Normal;
                } else if c == KEY_ENTER || c == 10 {
                    let found = if let Some(f) = current.as_mut() {
                        if sch_len > 1 {
                            f.set_search(&sch_buf[1..sch_len]);
                            if !f.find_next(true) {
                                let saved = f.cur_0based();
                                f.file_goto(0);
                                if !f.find_next(true) {
                                    f.file_goto(saved);
                                    false
                                } else {
                                    true
                                }
                            } else {
                                true
                            }
                        } else {
                            false
                        }
                    } else {
                        false
                    };
                    clear_scr();
                    if let Some(f) = current.as_ref() {
                        current_pos = f.aff_file();
                    }
                    if found {
                        draw_file_status(sl, &current);
                    } else {
                        sl.draw();
                        sl.left_str("Not found");
                    }
                    sch_len = 0;
                    mode = Mode::Normal;
                } else if c == KEY_BACKSPACE || c == 127 || c == 8 {
                    if sch_len > 1 {
                        sch_len -= 1;
                        sl.draw();
                        let s = core::str::from_utf8(&sch_buf[..sch_len]).unwrap_or("");
                        sl.left_str(s);
                    } else if sch_len == 1 {
                        sch_len = 0;
                        draw_file_status(sl, &current);
                        mode = Mode::Normal;
                    } else {
                        beep();
                    }
                } else if (32..=126).contains(&c) {
                    if sch_len < sch_buf.len() - 1 {
                        sch_buf[sch_len] = c as u8;
                        sch_len += 1;
                    }
                    sl.draw();
                    let s = core::str::from_utf8(&sch_buf[..sch_len]).unwrap_or("");
                    sl.left_str(s);
                }
            }
            Mode::Normal => {
                match c {
                    x if x == b':' as i32 => {
                        sl_buf[0] = b':';
                        sl_len = 1;
                        sl.draw();
                        sl.left_str(":");
                        mode = Mode::StatusLine;
                        continue;
                    }
                    x if x == b'/' as i32 => {
                        if current.is_some() {
                            sch_buf[0] = b'/';
                            sch_len = 1;
                            sl.draw();
                            sl.left_str("/");
                            mode = Mode::Search;
                        } else {
                            beep();
                        }
                        continue;
                    }
                    x if x == b'n' as i32 => {
                        if let Some(f) = current.as_mut() {
                            f.find_next(false);
                            clear_scr();
                            current_pos = f.aff_file();
                            draw_file_status(sl, &current);
                        } else {
                            beep();
                        }
                    }
                    x if x == b'j' as i32 || x == KEY_DOWN => {
                        if let Some(f) = current.as_mut() {
                            let prev = f.cur_1based();
                            if prev == f.jump(1) {
                                beep();
                                continue;
                            }
                            clear_scr();
                            current_pos = f.aff_file();
                            draw_file_status(sl, &current);
                        } else {
                            beep();
                        }
                    }
                    x if x == b'k' as i32 || x == KEY_UP => {
                        if let Some(f) = current.as_mut() {
                            let prev = f.cur_1based();
                            if prev == f.jump(-1) {
                                beep();
                                continue;
                            }
                            clear_scr();
                            current_pos = f.aff_file();
                            draw_file_status(sl, &current);
                        } else {
                            beep();
                        }
                    }
                    x if x == KEY_NPAGE => {
                        if let Some(f) = current.as_mut() {
                            let prev = f.cur_1based();
                            if prev == f.jump(lines() - 3) {
                                beep();
                                continue;
                            }
                            clear_scr();
                            current_pos = f.aff_file();
                            draw_file_status(sl, &current);
                        } else {
                            beep();
                        }
                    }
                    x if x == KEY_PPAGE => {
                        if let Some(f) = current.as_mut() {
                            let prev = f.cur_1based();
                            if prev == f.jump(3 - lines()) {
                                beep();
                                continue;
                            }
                            clear_scr();
                            current_pos = f.aff_file();
                            draw_file_status(sl, &current);
                        } else {
                            beep();
                        }
                    }
                    _ => {
                        beep();
                        continue;
                    }
                }
                move_cur(0, current_pos as i32);
            }
        }
    }
}
