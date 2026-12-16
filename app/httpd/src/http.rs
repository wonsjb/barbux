//! Pure `#![no_std]` HTTP/1.0 request parser, router, and response header formatter.

pub const SERVER_HEADER: &str = "Barbux-httpd/0.1 (i486; Rust)";
pub const CONTENT_TYPE_HTML: &str = "text/html; charset=utf-8";

pub const NOT_FOUND_HTML: &[u8] = b"<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\"><title>404 Not Found - Barbux OS</title><style>body{margin:0;min-height:100vh;display:grid;place-items:center;background:#0b1020;color:#e2e8f0;font-family:system-ui,sans-serif}.card{max-width:460px;padding:28px;border:1px solid #263459;border-radius:14px;background:#121931}h1{margin:0 0 8px;color:#f59e0b;font-size:1.5rem}p{margin:0 0 16px;color:#94a3b8;line-height:1.5}a{color:#22d3ee;text-decoration:none;font-weight:600}</style></head><body><main class=\"card\"><h1>404 &mdash; Not Found</h1><p>That resource does not exist on this Barbux OS server.</p><a href=\"/\">&larr; Back to Barbux OS</a></main></body></html>";

pub const METHOD_NOT_ALLOWED_HTML: &[u8] = b"<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\"><title>405 Method Not Allowed - Barbux OS</title><style>body{margin:0;min-height:100vh;display:grid;place-items:center;background:#0b1020;color:#e2e8f0;font-family:system-ui,sans-serif}.card{max-width:460px;padding:28px;border:1px solid #263459;border-radius:14px;background:#121931}h1{margin:0 0 8px;color:#f59e0b;font-size:1.5rem}p{margin:0;color:#94a3b8;line-height:1.5}</style></head><body><main class=\"card\"><h1>405 &mdash; Method Not Allowed</h1><p>Only GET and HEAD are supported by Barbux OS user-space httpd.</p></main></body></html>";

pub const BAD_REQUEST_HTML: &[u8] = b"<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\"><title>400 Bad Request - Barbux OS</title><style>body{margin:0;min-height:100vh;display:grid;place-items:center;background:#0b1020;color:#e2e8f0;font-family:system-ui,sans-serif}.card{max-width:460px;padding:28px;border:1px solid #263459;border-radius:14px;background:#121931}h1{margin:0 0 8px;color:#f59e0b;font-size:1.5rem}p{margin:0;color:#94a3b8;line-height:1.5}</style></head><body><main class=\"card\"><h1>400 &mdash; Bad Request</h1><p>Malformed HTTP request received by Barbux OS httpd.</p></main></body></html>";

#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub enum HttpMethod {
    Get,
    Head,
    Other,
}

impl HttpMethod {
    /// Return a short printable method label for access logs.
    pub const fn as_str(self) -> &'static str {
        match self {
            HttpMethod::Get => "GET",
            HttpMethod::Head => "HEAD",
            HttpMethod::Other => "OTHER",
        }
    }
}

#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub struct HttpRequest<'a> {
    pub method: HttpMethod,
    pub path: &'a [u8],
}

#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub enum HttpStatus {
    Ok200,
    BadRequest400,
    NotFound404,
    MethodNotAllowed405,
}

impl HttpStatus {
    /// Return the numeric HTTP status code.
    pub const fn code(self) -> u16 {
        match self {
            HttpStatus::Ok200 => 200,
            HttpStatus::BadRequest400 => 400,
            HttpStatus::NotFound404 => 404,
            HttpStatus::MethodNotAllowed405 => 405,
        }
    }

    /// Return the HTTP/1.0 reason phrase.
    pub const fn reason(self) -> &'static str {
        match self {
            HttpStatus::Ok200 => "OK",
            HttpStatus::BadRequest400 => "Bad Request",
            HttpStatus::NotFound404 => "Not Found",
            HttpStatus::MethodNotAllowed405 => "Method Not Allowed",
        }
    }
}

#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub enum RouteBody {
    IndexHtml,
    NotFoundHtml,
    MethodNotAllowedHtml,
    BadRequestHtml,
}

#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub struct HttpResponsePlan {
    pub status: HttpStatus,
    pub body: RouteBody,
    pub send_body: bool,
}

/// Find the end offset immediately following `\r\n\r\n` or `\n\n` in `buf`.
pub fn find_header_end(buf: &[u8]) -> Option<usize> {
    let mut i = 0usize;
    while i < buf.len() {
        if i + 1 < buf.len() && buf[i] == b'\n' && buf[i + 1] == b'\n' {
            return Some(i + 2);
        }
        if i + 3 < buf.len() && buf[i..i + 4] == *b"\r\n\r\n" {
            return Some(i + 4);
        }
        i += 1;
    }
    None
}

/// Parse the HTTP request line (method, normalized path without query/fragment, HTTP/x version).
pub fn parse_request_line(buf: &[u8]) -> Option<HttpRequest<'_>> {
    let line_end = buf.iter().position(|&b| b == b'\n').unwrap_or(buf.len());
    let mut line = &buf[..line_end];
    if line.last() == Some(&b'\r') {
        line = &line[..line.len() - 1];
    }

    let sp1 = line.iter().position(|&b| b == b' ')?;
    let method_raw = &line[..sp1];
    let rest = &line[sp1 + 1..];
    let sp2 = rest.iter().position(|&b| b == b' ')?;
    let target = &rest[..sp2];
    let version = &rest[sp2 + 1..];

    if method_raw.is_empty()
        || !method_raw.iter().all(|&b| b.is_ascii_graphic())
        || target.is_empty()
        || version.len() < 6
        || !version.starts_with(b"HTTP/")
        || version.contains(&b' ')
    {
        return None;
    }

    let path_end = target
        .iter()
        .position(|&b| b == b'?' || b == b'#')
        .unwrap_or(target.len());
    let path = &target[..path_end];
    if path.is_empty() || path[0] != b'/' {
        return None;
    }

    let method = match method_raw {
        b"GET" => HttpMethod::Get,
        b"HEAD" => HttpMethod::Head,
        _ => HttpMethod::Other,
    };

    Some(HttpRequest { method, path })
}

/// Decide the response status, body variant, and whether the body should be transmitted.
pub fn route_request(req: Option<HttpRequest<'_>>) -> HttpResponsePlan {
    let Some(req) = req else {
        return HttpResponsePlan {
            status: HttpStatus::BadRequest400,
            body: RouteBody::BadRequestHtml,
            send_body: true,
        };
    };

    if req.method == HttpMethod::Other {
        return HttpResponsePlan {
            status: HttpStatus::MethodNotAllowed405,
            body: RouteBody::MethodNotAllowedHtml,
            send_body: true,
        };
    }

    let send_body = req.method == HttpMethod::Get;
    if req.path == b"/" || req.path == b"/index.html" {
        HttpResponsePlan {
            status: HttpStatus::Ok200,
            body: RouteBody::IndexHtml,
            send_body,
        }
    } else {
        HttpResponsePlan {
            status: HttpStatus::NotFound404,
            body: RouteBody::NotFoundHtml,
            send_body,
        }
    }
}

struct ByteBufWriter<'a> {
    out: &'a mut [u8],
    pos: usize,
}

impl<'a> ByteBufWriter<'a> {
    fn write_bytes(&mut self, s: &[u8]) -> Option<()> {
        let end = self.pos.checked_add(s.len())?;
        if end > self.out.len() {
            return None;
        }
        self.out[self.pos..end].copy_from_slice(s);
        self.pos = end;
        Some(())
    }

    fn write_str(&mut self, s: &str) -> Option<()> {
        self.write_bytes(s.as_bytes())
    }

    fn write_usize(&mut self, mut n: usize) -> Option<()> {
        let mut rev = [0u8; 20];
        let mut len = 0usize;
        if n == 0 {
            rev[0] = b'0';
            len = 1;
        } else {
            while n > 0 {
                rev[len] = b'0' + (n % 10) as u8;
                n /= 10;
                len += 1;
            }
        }
        let mut i = len;
        while i > 0 {
            i -= 1;
            self.write_bytes(&rev[i..i + 1])?;
        }
        Some(())
    }
}

/// Format an HTTP/1.0 response header block into `out`, returning total byte count.
pub fn format_response_headers(
    status: HttpStatus,
    content_type: &str,
    body_len: usize,
    out: &mut [u8],
) -> Option<usize> {
    let mut w = ByteBufWriter { out, pos: 0 };
    w.write_str("HTTP/1.0 ")?;
    w.write_usize(status.code() as usize)?;
    w.write_str(" ")?;
    w.write_str(status.reason())?;
    w.write_str("\r\nContent-Type: ")?;
    w.write_str(content_type)?;
    w.write_str("\r\nContent-Length: ")?;
    w.write_usize(body_len)?;
    w.write_str("\r\nServer: ")?;
    w.write_str(SERVER_HEADER)?;
    w.write_str("\r\n")?;
    if status == HttpStatus::MethodNotAllowed405 {
        w.write_str("Allow: GET, HEAD\r\n")?;
    }
    w.write_str("Connection: close\r\n\r\n")?;
    Some(w.pos)
}
