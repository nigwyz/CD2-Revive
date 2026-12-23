# -*- coding: utf-8 -*-
# TROY Android boot loader (runs at pre_init through boot.py; added to its _CD_ALLOWED list).
# Waits for the engine's game_ext module, keeps the boot tick registered across startup reloads,
# then loads the ported PC agent on the main-thread logic tick.
import sys, os, time, threading, traceback

_TICK = 'troy_android_boot'
_DONE = [False]


def _dir():
    try:
        return cdrevive.DIR
    except Exception:
        return os.path.abspath('Documents/cdrevive')


def _log(msg):
    try:
        f = open(os.path.join(_dir(), 'troy.log'), 'a')
        f.write('[%s] %s\n' % (time.strftime('%H:%M:%S'), msg))
        f.close()
    except Exception:
        pass


def _load_agent(delta=0.0, *a):
    if _DONE[0]:
        return
    _DONE[0] = True
    try:
        import game_ext
        game_ext.unregisterLogicTick(_TICK)
    except Exception:
        pass
    try:
        import cc
        d = cc.Director.getInstance()
        sc = d.getRunningScene()
        vs = d.getVisibleSize()
        _log('engine ready scene=%r visible=%.0fx%.0f' % (sc is not None, float(vs.width), float(vs.height)))
    except Exception:
        _log('engine probe failed: ' + traceback.format_exc())
    path = os.path.join(_dir(), 'troy', 'esp_android.py')
    try:
        src = open(path, 'rb').read()
        code = cdrevive.compile(src, path)
        ns = {'__name__': 'troy_android', '__file__': path}
        exec code in ns
        _log('troy agent loaded from %s' % path)
    except Exception:
        _log('agent load failed:\n' + traceback.format_exc())


def _worker():
    # Startup reloads game_ext and can clear the logic-tick registry: reconcile every 0.5 s
    # until the tick has actually run (_load_agent sets _DONE).
    last = None
    for i in range(1200):
        time.sleep(0.5)
        if _DONE[0]:
            return
        try:
            import game_ext
        except Exception:
            continue
        try:
            if not game_ext.isRegisterLogicTick(_TICK):
                game_ext.registerLogicTick(_TICK, _load_agent, 0.25)
                if last is None or i - last >= 20:
                    _log('boot tick registered (try %d)' % i)
                    last = i
        except Exception:
            pass
    _log('boot: game_ext never became available')


threading.Thread(target=_worker, name='troy-boot').start()
_log('troy loader started')
