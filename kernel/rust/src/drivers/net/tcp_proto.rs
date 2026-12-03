//! Pure `#![no_std]` TCP framing, RFC 793 checksum, and connection state machine.

pub const TCP_FIN: u8 = 0x01;
pub const TCP_SYN: u8 = 0x02;
pub const TCP_RST: u8 = 0x04;
pub const TCP_PSH: u8 = 0x08;
pub const TCP_ACK: u8 = 0x10;
pub const TCP_URG: u8 = 0x20;

pub const TCP_HDR_MIN_LEN: usize = 20;
pub const TCP_MSS: u16 = 1460;

#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub enum TcpState {
    Closed,
    Listen,
    SynSent,
    SynReceived,
    Established,
    FinWait1,
    FinWait2,
    Closing,
    CloseWait,
    LastAck,
    Reset,
}

#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub struct TcpHeader {
    pub src_port: u16,
    pub dst_port: u16,
    pub seq: u32,
    pub ack: u32,
    pub data_offset: u8,
    pub flags: u8,
    pub window: u16,
    pub checksum: u16,
    pub urgent_ptr: u16,
}

#[inline]
pub fn seq_lt(a: u32, b: u32) -> bool {
    (a.wrapping_sub(b) as i32) < 0
}

#[inline]
pub fn seq_le(a: u32, b: u32) -> bool {
    (a.wrapping_sub(b) as i32) <= 0
}

#[inline]
pub fn seq_gt(a: u32, b: u32) -> bool {
    (a.wrapping_sub(b) as i32) > 0
}

#[inline]
pub fn seq_ge(a: u32, b: u32) -> bool {
    (a.wrapping_sub(b) as i32) >= 0
}

fn sum_words_be(acc: &mut u32, bytes: &[u8]) {
    let mut chunks = bytes.chunks_exact(2);
    for pair in &mut chunks {
        *acc += u16::from_be_bytes([pair[0], pair[1]]) as u32;
    }
    if let Some(&last) = chunks.remainder().first() {
        *acc += (last as u32) << 8;
    }
}

/// Compute the RFC 793 TCP checksum over the 12-byte IPv4 pseudo-header and `segment`
/// (with bytes `[16..18]` zeroed when generating, or populated when verifying).
pub fn tcp_checksum(src_ip: [u8; 4], dst_ip: [u8; 4], segment: &[u8]) -> u16 {
    let seg_len = (segment.len() as u16).to_be_bytes();
    let pseudo: [u8; 12] = [
        src_ip[0], src_ip[1], src_ip[2], src_ip[3], dst_ip[0], dst_ip[1], dst_ip[2], dst_ip[3],
        0, 6, seg_len[0], seg_len[1],
    ];
    let mut sum: u32 = 0;
    sum_words_be(&mut sum, &pseudo);
    sum_words_be(&mut sum, segment);
    while (sum >> 16) != 0 {
        sum = (sum & 0xffff) + (sum >> 16);
    }
    (!sum) as u16
}

/// Verify an incoming TCP segment's RFC 793 checksum against `(src_ip, dst_ip)`.
pub fn verify_tcp_checksum(src_ip: [u8; 4], dst_ip: [u8; 4], segment: &[u8]) -> bool {
    segment.len() >= TCP_HDR_MIN_LEN && tcp_checksum(src_ip, dst_ip, segment) == 0
}

/// Parse a raw TCP segment into its header fields and payload slice.
pub fn parse_tcp_segment(segment: &[u8]) -> Option<(TcpHeader, &[u8])> {
    if segment.len() < TCP_HDR_MIN_LEN {
        return None;
    }
    let data_offset = segment[12] >> 4;
    let hdr_bytes = (data_offset as usize) * 4;
    if data_offset < 5 || hdr_bytes > segment.len() {
        return None;
    }
    let hdr = TcpHeader {
        src_port: u16::from_be_bytes([segment[0], segment[1]]),
        dst_port: u16::from_be_bytes([segment[2], segment[3]]),
        seq: u32::from_be_bytes([segment[4], segment[5], segment[6], segment[7]]),
        ack: u32::from_be_bytes([segment[8], segment[9], segment[10], segment[11]]),
        data_offset,
        flags: segment[13],
        window: u16::from_be_bytes([segment[14], segment[15]]),
        checksum: u16::from_be_bytes([segment[16], segment[17]]),
        urgent_ptr: u16::from_be_bytes([segment[18], segment[19]]),
    };
    Some((hdr, &segment[hdr_bytes..]))
}

/// Encode a TCP header, optional 4-byte MSS option, and payload into `out`,
/// computing and writing the RFC 793 checksum. Returns the encoded byte length.
pub fn encode_tcp_segment(
    src_ip: [u8; 4],
    dst_ip: [u8; 4],
    hdr: &TcpHeader,
    mss_opt: Option<u16>,
    payload: &[u8],
    out: &mut [u8],
) -> Option<usize> {
    let hdr_len = if mss_opt.is_some() { 24 } else { TCP_HDR_MIN_LEN };
    let total_len = hdr_len.checked_add(payload.len())?;
    if total_len > out.len() {
        return None;
    }

    let sp = hdr.src_port.to_be_bytes();
    let dp = hdr.dst_port.to_be_bytes();
    let seq = hdr.seq.to_be_bytes();
    let ack = hdr.ack.to_be_bytes();
    let wnd = hdr.window.to_be_bytes();
    let urg = hdr.urgent_ptr.to_be_bytes();

    out[0..2].copy_from_slice(&sp);
    out[2..4].copy_from_slice(&dp);
    out[4..8].copy_from_slice(&seq);
    out[8..12].copy_from_slice(&ack);
    out[12] = ((hdr_len / 4) as u8) << 4;
    out[13] = hdr.flags;
    out[14..16].copy_from_slice(&wnd);
    out[16..18].copy_from_slice(&[0, 0]);
    out[18..20].copy_from_slice(&urg);

    if let Some(mss) = mss_opt {
        let m = mss.to_be_bytes();
        out[20..24].copy_from_slice(&[2, 4, m[0], m[1]]);
    }
    if !payload.is_empty() {
        out[hdr_len..total_len].copy_from_slice(payload);
    }

    let csum = tcp_checksum(src_ip, dst_ip, &out[..total_len]).to_be_bytes();
    out[16..18].copy_from_slice(&csum);
    Some(total_len)
}

#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub struct TcpStepResult {
    pub accept_offset: usize,
    pub accept_len: usize,
    pub send_ack: bool,
    pub send_syn_ack: bool,
    pub send_rst: bool,
    pub became_established: bool,
    pub peer_closed: bool,
    pub ack_advanced: bool,
}

impl TcpStepResult {
    const fn empty() -> Self {
        Self {
            accept_offset: 0,
            accept_len: 0,
            send_ack: false,
            send_syn_ack: false,
            send_rst: false,
            became_established: false,
            peer_closed: false,
            ack_advanced: false,
        }
    }
}

/// Core TCP connection state machine independent of kernel IRQ/memory primitives.
#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub struct TcpConn {
    pub state: TcpState,
    pub snd_una: u32,
    pub snd_nxt: u32,
    pub snd_wnd: u16,
    pub rcv_nxt: u32,
    pub peer_eof: bool,
}

impl TcpConn {
    pub const fn new(state: TcpState) -> Self {
        Self {
            state,
            snd_una: 0,
            snd_nxt: 0,
            snd_wnd: 0,
            rcv_nxt: 0,
            peer_eof: false,
        }
    }

    /// Process an incoming TCP segment against the current connection state and
    /// return the payload slice bounds to accept plus control actions to emit.
    pub fn on_segment(&mut self, hdr: &TcpHeader, payload_len: usize, rcv_wnd: u16) -> TcpStepResult {
        let mut res = TcpStepResult::empty();

        if self.state == TcpState::Closed || self.state == TcpState::Reset {
            if (hdr.flags & TCP_RST) == 0 {
                res.send_rst = true;
            }
            return res;
        }

        if (hdr.flags & TCP_RST) != 0 {
            self.state = TcpState::Reset;
            self.peer_eof = true;
            res.peer_closed = true;
            return res;
        }

        if self.state == TcpState::SynSent {
            if (hdr.flags & (TCP_SYN | TCP_ACK)) == (TCP_SYN | TCP_ACK) && hdr.ack == self.snd_nxt {
                self.snd_una = hdr.ack;
                self.snd_wnd = hdr.window;
                self.rcv_nxt = hdr.seq.wrapping_add(1);
                self.state = TcpState::Established;
                res.ack_advanced = true;
                res.became_established = true;
                res.send_ack = true;
            } else if (hdr.flags & TCP_SYN) != 0 && (hdr.flags & TCP_ACK) == 0 {
                self.rcv_nxt = hdr.seq.wrapping_add(1);
                self.state = TcpState::SynReceived;
                res.send_syn_ack = true;
            } else if (hdr.flags & TCP_ACK) != 0 && hdr.ack != self.snd_nxt {
                res.send_rst = true;
            }
            return res;
        }

        if self.state == TcpState::SynReceived {
            if (hdr.flags & TCP_SYN) != 0 && (hdr.flags & TCP_ACK) == 0 {
                if hdr.seq.wrapping_add(1) == self.rcv_nxt {
                    res.send_syn_ack = true;
                }
                return res;
            }
            if (hdr.flags & TCP_ACK) != 0 {
                if seq_gt(hdr.ack, self.snd_una) && seq_le(hdr.ack, self.snd_nxt) {
                    self.snd_una = hdr.ack;
                    self.snd_wnd = hdr.window;
                    self.state = TcpState::Established;
                    res.ack_advanced = true;
                    res.became_established = true;
                } else {
                    res.send_rst = true;
                    return res;
                }
            } else {
                return res;
            }
        }

        if (hdr.flags & TCP_ACK) != 0 {
            self.snd_wnd = hdr.window;
            if seq_gt(hdr.ack, self.snd_una) && seq_le(hdr.ack, self.snd_nxt) {
                self.snd_una = hdr.ack;
                res.ack_advanced = true;
                if self.state == TcpState::FinWait1 && self.snd_una == self.snd_nxt {
                    self.state = TcpState::FinWait2;
                } else if matches!(self.state, TcpState::Closing | TcpState::LastAck)
                    && self.snd_una == self.snd_nxt
                {
                    self.state = TcpState::Closed;
                }
            }
        }

        if (hdr.flags & TCP_SYN) != 0 {
            res.send_ack = true;
        }

        let seg_end = hdr.seq.wrapping_add(payload_len as u32);
        let can_recv_data = matches!(
            self.state,
            TcpState::Established | TcpState::FinWait1 | TcpState::FinWait2
        );

        if can_recv_data && payload_len > 0 {
            if hdr.seq == self.rcv_nxt {
                let take = payload_len.min(rcv_wnd as usize);
                res.accept_offset = 0;
                res.accept_len = take;
                self.rcv_nxt = self.rcv_nxt.wrapping_add(take as u32);
                res.send_ack = true;
            } else if seq_lt(hdr.seq, self.rcv_nxt) && seq_gt(seg_end, self.rcv_nxt) {
                let skip = self.rcv_nxt.wrapping_sub(hdr.seq) as usize;
                let rem = payload_len - skip;
                let take = rem.min(rcv_wnd as usize);
                res.accept_offset = skip;
                res.accept_len = take;
                self.rcv_nxt = self.rcv_nxt.wrapping_add(take as u32);
                res.send_ack = true;
            } else {
                // Duplicate or out-of-order data segment: re-ACK rcv_nxt
                res.send_ack = true;
            }
        } else if payload_len > 0 {
            res.send_ack = true;
        }

        if (hdr.flags & TCP_FIN) != 0 {
            if seg_end == self.rcv_nxt && !self.peer_eof {
                self.rcv_nxt = self.rcv_nxt.wrapping_add(1);
                self.peer_eof = true;
                res.peer_closed = true;
                res.send_ack = true;
                self.state = match self.state {
                    TcpState::Established => TcpState::CloseWait,
                    TcpState::FinWait1 => {
                        if self.snd_una == self.snd_nxt {
                            TcpState::Closed
                        } else {
                            TcpState::Closing
                        }
                    }
                    TcpState::FinWait2 => TcpState::Closed,
                    other => other,
                };
            } else if seg_end != self.rcv_nxt || self.peer_eof {
                res.send_ack = true;
            }
        }

        res
    }
}
