"""
Convert report.md directly to report.pdf using fpdf2.
Pure Python - no external C libraries needed.
"""

import os
import sys
import re
from fpdf import FPDF


class ReportPDF(FPDF):
    """Custom PDF class with header/footer and markdown-aware rendering."""

    def header(self):
        self.set_font('Helvetica', 'I', 8)
        self.set_text_color(128, 128, 128)
        self.cell(0, 5, 'CS4031 - Compiler Construction | Assignment 02', align='L')
        self.cell(0, 5, '23i-0634 & 23i-0650 | Section D', align='R', new_x="LMARGIN", new_y="NEXT")
        self.line(10, self.get_y(), 200, self.get_y())
        self.ln(3)

    def footer(self):
        self.set_y(-15)
        self.set_font('Helvetica', 'I', 8)
        self.set_text_color(128, 128, 128)
        self.cell(0, 10, f'Page {self.page_no()}/{{nb}}', align='C')

    def add_title(self, text):
        self.set_font('Helvetica', 'B', 20)
        self.set_text_color(26, 26, 46)
        self.cell(0, 12, text, new_x="LMARGIN", new_y="NEXT")
        self.ln(2)

    def add_subtitle(self, text):
        self.set_font('Helvetica', 'B', 10)
        self.set_text_color(80, 80, 80)
        self.cell(0, 7, text, new_x="LMARGIN", new_y="NEXT")

    def add_h2(self, text):
        self.ln(4)
        self.set_font('Helvetica', 'B', 15)
        self.set_text_color(22, 33, 62)
        self.cell(0, 10, text, new_x="LMARGIN", new_y="NEXT")
        y = self.get_y()
        self.set_draw_color(200, 200, 200)
        self.line(10, y, 200, y)
        self.ln(3)

    def add_h3(self, text):
        self.ln(2)
        self.set_font('Helvetica', 'B', 12)
        self.set_text_color(15, 52, 96)
        self.cell(0, 8, text, new_x="LMARGIN", new_y="NEXT")
        self.ln(1)

    def add_h4(self, text):
        self.ln(1)
        self.set_font('Helvetica', 'B', 11)
        self.set_text_color(51, 51, 51)
        self.cell(0, 7, text, new_x="LMARGIN", new_y="NEXT")
        self.ln(1)

    def add_paragraph(self, text):
        self.set_font('Helvetica', '', 10)
        self.set_text_color(34, 34, 34)
        # Handle bold markers ** **
        text = self.clean_md_inline(text)
        self.multi_cell(0, 5.5, text)
        self.ln(2)

    def add_bullet(self, text, indent=0):
        self.set_font('Helvetica', '', 10)
        self.set_text_color(34, 34, 34)
        text = self.clean_md_inline(text)
        x = self.get_x() + indent
        self.set_x(x)
        self.multi_cell(0, 5.5, '-  ' + text)
        self.ln(1)

    def add_numbered(self, num, text, indent=0):
        self.set_font('Helvetica', '', 10)
        self.set_text_color(34, 34, 34)
        text = self.clean_md_inline(text)
        x = self.get_x() + indent
        self.set_x(x)
        self.multi_cell(0, 5.5, f'{num}. {text}')
        self.ln(1)

    def add_code_block(self, lines):
        self.set_font('Courier', '', 8.5)
        self.set_text_color(34, 34, 34)
        self.set_fill_color(244, 244, 244)
        self.set_draw_color(221, 221, 221)

        # Calculate block height
        x_start = self.get_x()
        y_start = self.get_y()

        # Check if we need a page break
        total_h = len(lines) * 4.5 + 6
        if y_start + total_h > 270:
            self.add_page()
            y_start = self.get_y()

        # Draw background
        self.rect(10, y_start, 190, total_h, 'DF')
        self.ln(3)

        for line in lines:
            if self.get_y() > 275:
                self.add_page()
                self.set_font('Courier', '', 8.5)
                self.set_text_color(34, 34, 34)
            self.set_x(13)
            # Truncate very long lines
            if len(line) > 110:
                line = line[:107] + '...'
            self.cell(0, 4.5, line, new_x="LMARGIN", new_y="NEXT")

        self.ln(4)

    def add_table(self, headers, rows):
        """Draw a simple table."""
        self.set_font('Helvetica', '', 9)

        # Calculate column widths based on content
        n_cols = len(headers)
        available_width = 190
        col_width = available_width / n_cols

        # Check if we need a page break
        total_h = (len(rows) + 1) * 7 + 4
        if self.get_y() + total_h > 270:
            self.add_page()

        # Header row
        self.set_fill_color(22, 33, 62)
        self.set_text_color(255, 255, 255)
        self.set_font('Helvetica', 'B', 9)
        for h in headers:
            h = self.clean_md_inline(h.strip())
            self.cell(col_width, 7, h, border=1, fill=True, align='L')
        self.ln()

        # Data rows
        self.set_text_color(34, 34, 34)
        self.set_font('Helvetica', '', 9)
        for i, row in enumerate(rows):
            if i % 2 == 0:
                self.set_fill_color(248, 249, 250)
            else:
                self.set_fill_color(255, 255, 255)

            if self.get_y() > 275:
                self.add_page()
                self.set_font('Helvetica', '', 9)

            for cell_text in row:
                cell_text = self.clean_md_inline(cell_text.strip())
                self.cell(col_width, 7, cell_text, border=1, fill=True, align='L')
            self.ln()

        self.ln(3)

    def add_separator(self):
        self.ln(2)
        y = self.get_y()
        self.set_draw_color(22, 33, 62)
        self.set_line_width(0.5)
        self.line(10, y, 200, y)
        self.set_line_width(0.2)
        self.ln(4)

    @staticmethod
    def clean_md_inline(text):
        """Remove markdown inline formatting markers for plain text rendering."""
        # Remove bold **text** and __text__
        text = re.sub(r'\*\*(.+?)\*\*', r'\1', text)
        text = re.sub(r'__(.+?)__', r'\1', text)
        # Remove italic *text* and _text_
        text = re.sub(r'\*(.+?)\*', r'\1', text)
        text = re.sub(r'(?<!\w)_(.+?)_(?!\w)', r'\1', text)
        # Remove inline code `text`
        text = re.sub(r'`(.+?)`', r'\1', text)
        # Remove links [text](url) -> text
        text = re.sub(r'\[(.+?)\]\(.+?\)', r'\1', text)
        # Clean up special unicode chars that might not render
        text = text.replace('\u2014', '-')  # em dash
        text = text.replace('\u2013', '-')  # en dash
        text = text.replace('\u2019', "'")  # right single quote
        text = text.replace('\u201c', '"')  # left double quote
        text = text.replace('\u201d', '"')  # right double quote
        text = text.replace('\u03b1', 'alpha')
        text = text.replace('\u03b2', 'beta')
        text = text.replace('\u03b5', 'epsilon')
        text = text.replace('\u03b3', 'gamma')
        text = text.replace('\u03b4', 'delta')
        # Remove any remaining non-latin1 characters
        text = text.encode('latin-1', errors='replace').decode('latin-1')
        return text


def parse_table(lines, start_idx):
    """Parse a markdown table starting at start_idx. Returns (headers, rows, end_idx)."""
    header_line = lines[start_idx].strip()
    headers = [h.strip() for h in header_line.split('|') if h.strip()]

    # Skip separator line
    end_idx = start_idx + 2  # skip header + separator

    rows = []
    while end_idx < len(lines):
        line = lines[end_idx].strip()
        if not line or not line.startswith('|'):
            break
        cells = [c.strip() for c in line.split('|') if c.strip()]
        rows.append(cells)
        end_idx += 1

    return headers, rows, end_idx


def sanitize(text):
    """Ensure text only contains latin-1 compatible characters."""
    text = text.replace('\u2014', '-')   # em dash
    text = text.replace('\u2013', '-')   # en dash
    text = text.replace('\u2019', "'")   # right single quote
    text = text.replace('\u201c', '"')   # left double quote
    text = text.replace('\u201d', '"')   # right double quote
    text = text.replace('\u2018', "'")   # left single quote
    text = text.replace('\u2022', '-')   # bullet
    text = text.replace('\u2192', '->')  # right arrow
    text = text.replace('\u2190', '<-')  # left arrow
    text = text.replace('\u2264', '<=')  # less-equal
    text = text.replace('\u2265', '>=')  # greater-equal
    text = text.replace('\u2260', '!=')  # not-equal
    text = text.replace('\u03b1', 'alpha')
    text = text.replace('\u03b2', 'beta')
    text = text.replace('\u03b5', 'epsilon')
    text = text.replace('\u03b3', 'gamma')
    text = text.replace('\u03b4', 'delta')
    # Subscript digits
    for i_sub, ch in enumerate('\u2080\u2081\u2082\u2083\u2084\u2085\u2086\u2087\u2088\u2089'):
        text = text.replace(ch, str(i_sub))
    # Replace any other non-latin1 with ?
    text = text.encode('latin-1', errors='replace').decode('latin-1')
    return text


def render_md_to_pdf(md_file, pdf_file):
    """Parse markdown and render to PDF."""
    with open(md_file, 'r', encoding='utf-8') as f:
        lines = f.readlines()

    # Sanitize all lines upfront
    lines = [sanitize(l) for l in lines]

    pdf = ReportPDF()
    pdf.alias_nb_pages()
    pdf.set_auto_page_break(auto=True, margin=20)
    pdf.add_page()

    i = 0
    in_code_block = False
    code_lines = []
    numbered_counter = 0

    while i < len(lines):
        line = lines[i].rstrip('\n').rstrip('\r')
        stripped = line.strip()

        # Code blocks
        if stripped.startswith('```'):
            if in_code_block:
                # End of code block
                pdf.add_code_block(code_lines)
                code_lines = []
                in_code_block = False
            else:
                # Start of code block
                in_code_block = True
                code_lines = []
            i += 1
            continue

        if in_code_block:
            code_lines.append(line)
            i += 1
            continue

        # Empty line
        if not stripped:
            numbered_counter = 0
            i += 1
            continue

        # Horizontal rule
        if stripped == '---' or stripped == '***' or stripped == '___':
            pdf.add_separator()
            i += 1
            continue

        # H1
        if stripped.startswith('# ') and not stripped.startswith('## '):
            text = stripped[2:]
            pdf.add_title(text)
            i += 1
            continue

        # H2
        if stripped.startswith('## '):
            text = stripped[3:]
            pdf.add_h2(text)
            i += 1
            continue

        # H3
        if stripped.startswith('### '):
            text = stripped[4:]
            pdf.add_h3(text)
            i += 1
            continue

        # H4
        if stripped.startswith('#### '):
            text = stripped[5:]
            pdf.add_h4(text)
            i += 1
            continue

        # Table detection
        if '|' in stripped and i + 1 < len(lines):
            next_line = lines[i + 1].strip() if i + 1 < len(lines) else ''
            if re.match(r'^[\|\s\-:]+$', next_line) and '|' in next_line:
                headers, rows, end_idx = parse_table(lines, i)
                if headers:
                    pdf.add_table(headers, rows)
                i = end_idx
                continue

        # Bullet list
        if stripped.startswith('- ') or stripped.startswith('* '):
            text = stripped[2:]
            indent = len(line) - len(line.lstrip())
            pdf.add_bullet(text, indent=indent)
            i += 1
            continue

        # Numbered list
        match = re.match(r'^(\d+)\.\s+(.+)', stripped)
        if match:
            num = match.group(1)
            text = match.group(2)
            pdf.add_numbered(num, text)
            i += 1
            continue

        # Regular paragraph
        # Collect consecutive non-empty, non-special lines
        para_lines = [stripped]
        i += 1
        while i < len(lines):
            next_stripped = lines[i].strip()
            if (not next_stripped or
                next_stripped.startswith('#') or
                next_stripped.startswith('```') or
                next_stripped.startswith('- ') or
                next_stripped.startswith('* ') or
                next_stripped.startswith('---') or
                re.match(r'^\d+\.\s', next_stripped) or
                ('|' in next_stripped and i + 1 < len(lines) and
                 re.match(r'^[\|\s\-:]+$', lines[i+1].strip() if i+1 < len(lines) else ''))):
                break
            para_lines.append(next_stripped)
            i += 1

        pdf.add_paragraph(' '.join(para_lines))
        continue

    pdf.output(pdf_file)


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    md_file = os.path.join(script_dir, 'report.md')
    pdf_file = os.path.join(script_dir, 'report.pdf')

    if not os.path.exists(md_file):
        print(f"Error: {md_file} not found!")
        sys.exit(1)

    print("Converting report.md -> report.pdf ...")
    render_md_to_pdf(md_file, pdf_file)
    print(f"Done! Created: {pdf_file}")


if __name__ == '__main__':
    main()
