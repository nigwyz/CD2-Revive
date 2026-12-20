# -*- coding: utf-8 -*-
"""Non-blocking TCP client for the overlay bridge (127.0.0.1:47778), newline-delimited JSON."""
from __future__ import absolute_import

import errno
import select
import socket
import time

from troy.bridge.codec import decode, encode, to_bytes, to_text
from troy.util.log import log

_MAX_OUTBUF = 262144


class BridgeClient(object):
    def __init__(self, host='127.0.0.1', port=47778):
        self.host = host
        self.port = port
        self.sock = None
        self.inbox = []
        self.outbuf = ''
        self.rx = ''
        self.last_try = 0.0
        self.connected = False
        self.sent_frames = 0

    @property
    def _invalid(self):
        return ~0

    def _connect(self):
        self.last_try = time.time()
        s = None
        try:
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.settimeout(0.25)
            s.connect((self.host, self.port))
            try:
                s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            except Exception:
                pass
            s.setblocking(0)
            self.sock = s
            self.connected = True
            self.rx = ''
            log('bridge connected %s:%d' % (self.host, self.port))
        except Exception:
            if s is not None:
                try:
                    s.close()
                except Exception:
                    pass
            self.sock = None
            self.connected = False

    def _drop(self, why):
        try:
            if self.sock is not None:
                self.sock.close()
        except Exception:
            pass
        self.sock = None
        self.connected = False
        self.last_try = time.time()
        self.outbuf = ''
        log('bridge disconnected (%s)' % why)

    def _flush(self):
        while self.outbuf and self.sock is not None:
            try:
                n = self.sock.send(to_bytes(self.outbuf))
            except socket.error as ex:
                code = getattr(ex, 'errno', None)
                if code in (errno.EAGAIN, errno.EWOULDBLOCK):
                    return
                self._drop('send err %r' % (ex,))
                return
            except Exception as ex:
                self._drop('send err %r' % (ex,))
                return
            if not n:
                return
            self.outbuf = self.outbuf[n:]

    def send(self, obj):
        """Queues one JSON message; flushed non-blockingly in poll()."""
        if len(self.outbuf) > _MAX_OUTBUF:
            self.outbuf = ''
        self.outbuf += encode(obj) + '\n'
        self.sent_frames += 1
        if self.sock is not None:
            self._flush()

    def poll(self):
        """Connects if needed, sends queued data and parses complete incoming lines into inbox."""
        now = time.time()
        if self.sock is None and (now - self.last_try) > 1.0:
            self._connect()
        if self.sock is None:
            return self.inbox
        try:
            wlist = [self.sock] if self.outbuf else []
            r, w, x = select.select([self.sock], wlist, [self.sock], 0.0)
        except Exception as ex:
            self._drop('select err %r' % (ex,))
            return self.inbox
        if x:
            self._drop('socket exception')
            return self.inbox
        if w:
            self._flush()
        if r:
            try:
                data = self.sock.recv(65536)
            except socket.error as ex:
                code = getattr(ex, 'errno', None)
                if code not in (errno.EAGAIN, errno.EWOULDBLOCK):
                    self._drop('recv err %r' % (ex,))
                return self.inbox
            except Exception as ex:
                self._drop('recv err %r' % (ex,))
                return self.inbox
            if not data:
                self._drop('eof')
                return self.inbox
            self.rx += to_text(data)
            while '\n' in self.rx:
                line, self.rx = self.rx.split('\n', 1)
                line = line.strip()
                if not line:
                    continue
                msg = decode(line)
                if msg is not None:
                    self.inbox.append(msg)
            if len(self.rx) > 262144:
                self.rx = ''
        return self.inbox
