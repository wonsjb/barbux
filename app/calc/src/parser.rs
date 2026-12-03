//! Pure integer recursive-descent expression parser for `calc`.

#[derive(Debug, Copy, Clone, PartialEq, Eq)]
pub enum CalcErr {
    Syntax,
    DivZero,
    NegExp,
}

struct ExprParser<'a> {
    s: &'a [u8],
    pos: usize,
}

impl<'a> ExprParser<'a> {
    fn new(s: &'a [u8]) -> Self {
        Self { s, pos: 0 }
    }

    fn skip_ws(&mut self) {
        while self.pos < self.s.len() && self.s[self.pos].is_ascii_whitespace() {
            self.pos += 1;
        }
    }

    fn peek(&mut self) -> Option<u8> {
        self.skip_ws();
        self.s.get(self.pos).copied()
    }

    fn parse_expr(&mut self) -> Result<i32, CalcErr> {
        let mut lhs = self.parse_term()?;
        while let Some(op) = self.peek() {
            if op == b'+' || op == b'-' {
                self.pos += 1;
                let rhs = self.parse_term()?;
                lhs = if op == b'+' {
                    lhs.wrapping_add(rhs)
                } else {
                    lhs.wrapping_sub(rhs)
                };
            } else {
                break;
            }
        }
        Ok(lhs)
    }

    fn parse_term(&mut self) -> Result<i32, CalcErr> {
        let mut lhs = self.parse_unary()?;
        while let Some(op) = self.peek() {
            if op == b'*' || op == b'/' {
                self.pos += 1;
                let rhs = self.parse_unary()?;
                if op == b'*' {
                    lhs = lhs.wrapping_mul(rhs);
                } else {
                    if rhs == 0 {
                        return Err(CalcErr::DivZero);
                    }
                    lhs = lhs.wrapping_div(rhs);
                }
            } else {
                break;
            }
        }
        Ok(lhs)
    }

    fn parse_unary(&mut self) -> Result<i32, CalcErr> {
        match self.peek() {
            Some(b'-') => {
                self.pos += 1;
                Ok(self.parse_unary()?.wrapping_neg())
            }
            Some(b'+') => {
                self.pos += 1;
                self.parse_unary()
            }
            _ => self.parse_power(),
        }
    }

    fn parse_power(&mut self) -> Result<i32, CalcErr> {
        let base = self.parse_primary()?;
        if self.peek() == Some(b'^') {
            self.pos += 1;
            let exp = self.parse_unary()?;
            if exp < 0 {
                return Err(CalcErr::NegExp);
            }
            let mut acc: i32 = 1;
            for _ in 0..(exp as u32) {
                acc = acc.wrapping_mul(base);
            }
            return Ok(acc);
        }
        Ok(base)
    }

    fn parse_primary(&mut self) -> Result<i32, CalcErr> {
        match self.peek() {
            Some(b'(') => {
                self.pos += 1;
                let val = self.parse_expr()?;
                if self.peek() != Some(b')') {
                    return Err(CalcErr::Syntax);
                }
                self.pos += 1;
                Ok(val)
            }
            Some(c) if c.is_ascii_digit() => {
                let mut val: i32 = 0;
                while let Some(&d) = self.s.get(self.pos) {
                    if !d.is_ascii_digit() {
                        break;
                    }
                    val = val.wrapping_mul(10).wrapping_add((d - b'0') as i32);
                    self.pos += 1;
                }
                Ok(val)
            }
            _ => Err(CalcErr::Syntax),
        }
    }
}

/// Evaluate one expression line (`+`, `-`, `*`, `/`, unary `+/-`, `^`, parentheses).
pub fn eval_line(line: &[u8]) -> Result<i32, CalcErr> {
    let mut parser = ExprParser::new(line);
    let val = parser.parse_expr()?;
    parser.skip_ws();
    if parser.pos != line.len() {
        return Err(CalcErr::Syntax);
    }
    Ok(val)
}
