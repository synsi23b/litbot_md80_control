from litrobotics_control.synrpc_usbcon import PacketHandler, commandMsg, motorconfigMsg, motorcontrolMsg, motorstatusMsg, verboseMsg
from random import randint
import queue
from typing import List

_ph = None


def print_verbose(msg: verboseMsg):
    print(msg.message)


_idle = None
_wait_idle = None
_prev_msg = ""
_slow = 500

def print_mot_stat(msg: motorstatusMsg):
    global _prev_msg
    global _slow
    #smsg = f"Pos {list(msg.position)} Speed {list(msg.speed)} Goal {list(msg.goal)} Mask {msg.mask}"
    smsg = f"Pos {list(msg.position)}"
    _slow = _slow - 1
    if smsg != _prev_msg and _slow <= 0:
        _prev_msg = smsg
        _slow = 500
        # print(smsg)


def print_mot_cfg(msg: motorconfigMsg):
    print(f"Config Motor {msg.motor} -> Reverse {bool(msg.reverse)}")


def init():
    global _ph
    global _idle
    global _wait_idle
    if _ph is not None:
        return
    _idle = queue.Queue(maxsize=1)
    _wait_idle = queue.Queue(maxsize=1)
    _ph = PacketHandler()
    _ph.addMessageHandler(verboseMsg, print_verbose)
    _ph.addMessageHandler(motorstatusMsg, print_mot_stat)
    _ph.addMessageHandler(motorconfigMsg, print_mot_cfg)
    _ph.start()
    if not _ph.wait_for_ready():
        exit(1)


def wait_for_idle():
    _wait_idle.put(True)
    _idle.get()


def get_motor_cfg():
    msg = motorconfigMsg()
    msg.motor = 0
    _ph.sendMessage(msg)


def config_motor(number: int, reversed: bool):
    if number < 1 or number > 5:
        print("Illegal Motor number")
        return
    msg = motorconfigMsg()
    msg.motor = number
    msg.reverse = 1 if reversed else 0
    _ph.sendMessage(msg)


def enable_motor(number: int, enable: bool):
    if number > 5:
        print("Illegal Motor number: max 5")
        return
    number = number * 10
    if enable:
        number += 1
    msg = commandMsg()
    msg.command = number
    _ph.sendMessage(msg)


def init_motor(number: int):
    if number > 5:
        print("Illegal Motor number: max 5")
        return
    number = number * 10 + 2
    msg = commandMsg()
    msg.command = number
    _ph.sendMessage(msg)


def set_motor_speed(speed_hz: List[int], use_motor: List[bool]=[True, True, True, True, True], id: int = 0):
    if len(speed_hz) != 5:
        print("Illegal speed_hz count")
        return
    if len(use_motor) != 5:
        print("Illegal use_motor count")
        return
    msg = motorcontrolMsg()
    speed_hz = [-32768 if x < -32768 else x for x in speed_hz]
    speed_hz = [32767 if x > 32767 else x for x in speed_hz]
    msg.speed = speed_hz
    mask = 0
    for i, use in zip(range(0, 5), use_motor):
        if use:
            mask = mask | (1 << i)
    msg.mask = mask
    if id == 0:
        msg.id = randint(1, 9999999)
    else:
        msg.id = id
    _ph.sendMessage(msg)


def set_single_motor_speed(motor:int, speed_hz):
    s = [speed_hz] * 5
    u = [False] * 5
    u[motor] = True
    set_motor_speed(s, u)