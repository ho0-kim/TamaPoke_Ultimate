"""Check the exact staged snapshot. Report paths and rule names, never matched secrets."""
import re
import subprocess
import sys


def git(*args):
    return subprocess.check_output(['git', *args])


def inspect(name, data):
    if re.search(r'(?i)(?:^|/)(?:AGENTS\.md|[^/]*review\.(?:json|html)|\.env(?:\..*)?|'
                 r'[^/]*\.nvs(?:\..*)?|tamapoke-save-.*\.txt|secrets\.h|[^/]*\.(?:key|p12))$', name):
        yield 'local file'
    if re.search(rb'(?:/Users/|/home/|/private/var/folders/|[A-Za-z]:\\Users\\)[\w.-]+[/\\]', data):
        yield 'home or temporary path'
    if re.search(rb'(?:gh[pousr]_[a-zA-Z0-9]{30,}|github_pat_[\w]{30,}|-----BEGIN (?:RSA |EC |OPENSSH |ENCRYPTED )?PRIVATE KEY-----(?!\x00))', data):
        yield 'access token or private key'
    if b'\0' in data:
        return
    if not name.startswith(('third_party/', 'web/vendor/')):
        if re.search(rb'[\w.+-]+@[\w.-]+\.[A-Za-z]{2,}\b', data):
            yield 'email address'
        if re.search(rb'''(?im)^\s*(?:#define\s+|(?:const\s+)?char\s*\*?\s*)?(?:wifi_?)?(?:ssid|password|passphrase|psk)\s*(?:\[\])?\s*=?\s*["'][^"'\n]+["']''', data):
            yield 'Wi-Fi literal'
        if re.search(rb'(?:\.\.[/\\])+TamaPoke[_-]', data):
            yield 'sibling checkout'


def main():
    records = git('ls-files', '--stage', '-z').split(b'\0')[:-1]
    errors = []
    with subprocess.Popen(['git', 'cat-file', '--batch'], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as blobs:
        for record in records:
            head, path = record.split(b'\t', 1)
            mode, oid, stage = head.split()
            if mode not in (b'100644', b'100755') or stage != b'0':
                sys.exit('Resolve non-file or unmerged index entry: ' + path.decode())
            blobs.stdin.write(oid + b'\n')
            blobs.stdin.flush()
            _, kind, size = blobs.stdout.readline().split()
            data = blobs.stdout.read(int(size))
            if kind != b'blob' or blobs.stdout.read(1) != b'\n':
                sys.exit('Unexpected index data')
            name = path.decode()
            errors.extend(f'{name}: {rule}' for rule in inspect(name, data))
        blobs.stdin.close()
    if blobs.returncode or errors:
        sys.exit('\n'.join(errors) or 'git cat-file failed')
    print(f'Checked {len(records)} staged files, including firmware and packs')


if __name__ == '__main__':
    main()
