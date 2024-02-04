import struct
import threading
import usb.core
import array
import sys
from time import sleep

# transmitting over usb happens in packets of up to 64 byte
# if we send exactly 64 bytes, the host is not
# sure wether or not the transmission is finished.
# it will than ask the again and we need to transmit a zero length packet
# so by defining the max size at 127 we can finish any transmission in 2 steps and can optimize the device buffer easily
SYNRPC_MAX_MSGSIZE = 127


class _Array(object):
    def __init__(self, parentlist, start, end):
        self._parent = parentlist
        self._start = start
        self._end = end

    def __len__(self):
        return self._end - self._start

    def __getitem__(self, key):
        return self._parent[self._getParentIdx(key)]
        
    def __setitem__(self, key, val):
        self._parent[self._getParentIdx(key)] = val

    def _getParentIdx(self, key):
        if key >= 0:
            key = self._start + key
            if key >= self._end:
                raise IndexError()
        else:
            key = self._end + key # key is negativ, iterate reverse
            if key < self._start:
                raise IndexError()
        return key

    def __iter__(self):
        return _Array._Iter(self._parent, self._start, self._end)

    def __reversed__(self):
        return _Array._Iter(self._parent, self._start, self._end)


    class _Iter:
        def __init__(self, parent, start, stop):
            self._parent = parent
            self._current = start
            self._stop = stop

        def __next__(self):
            if self._current < self._stop:
                val = self._current
                self._current += 1
                return self._parent[val]
            else:
                raise StopIteration()

        next = __next__  # Python 2 compatibility


    class _RevIter:
        def __init__(self, parent, start, stop):
            self._parent = parent
            self._current = stop - 1
            self._stop = start

        def __next__(self):
            if self._current >= self._stop:
                val = self._current
                self._current -= 1
                return self._parent[val]
            else:
                raise StopIteration()

        next = __next__  # Python 2 compatibility


class PacketHandler:
    """Receive and send SynRPCMessages using this handler.
example usage ->
mymsg = BarFooMsg()
mymsg.bla = int('7AAAAAAA', 16)
mymsg.nignog = int('BBBB', 16)
mymsg.data = [int('CC', 16)] * 10

def barfoohhandler(msg):
    print hex(msg.bla), hex(msg.nignog), st

ph = PacketHandler()
ph.addMessageHandler(BarFooMsg, barfoohandler)
ph.start()

while True:
    ph.sendMessage(mymsg)
    sleep(1)
"""
    def __init__(self):
        self._running = False
        self._usbdev = None
        self._recthread = threading.Thread(target=self._receiver)

    def start(self):
        self._running = True
        self._recthread.start()

    def wait_for_ready(self):
        sleep(0.5)
        while self._running:
            if self._usbdev is not None:
                return True
            sleep(0.5)
        print("Wait for USB device failed, could not be found")
        return False

    def shutdown(self):
        self._running = False
        self._recthread.join(2.0)
        self._usbdev = None

    def addMessageHandler(self, MsgClass, handler):
        _msgHandlers[MsgClass._type] = handler

    def sendMessage(self, message):
        ret = False
        if self._usbdev:
            msg = array.array('B', message._serialize())
            try:
                ret = self._usbdev.write(0x01, msg, 1000)
                ret = (ret - 5) == message._size
            except usb.core.USBTimeoutError as e:
                print(e)
        return ret

    def _receiver(self):
        while self._running:

            buffer = array.array('B')
            # find and reset the usb device
            dev = usb.core.find(idVendor=0x0483, idProduct=0x5740)
            if not dev:
                print("Couldn't find SynRPC device")
                self._running = False
            else:
                print("synrpc: found device -> reseting")
                dev.reset()
                print("synrpc: checking kernel driver")
                if dev.is_kernel_driver_active(1):
                    print("synrpc: active -> attempt detach")
                    dev.detach_kernel_driver(1)
                print("synrpc: loading device default configuration")
                dev.set_configuration()
                self._usbdev = dev
                print("synrpc: reset done, running read loop")
            while self._running:
                # try to read up to 64 bytes with a 1000 millisec timeout just to be able to leave the loop
                # the function will return after a single bulk transfer of even less than 64 bytes
                try:
                    arr = dev.read(0x81, 64, 1000)
                    buffer.extend(arr)
                except usb.core.USBTimeoutError:
                    continue
                except usb.core.USBError as e:
                    print('usb.core.USBError', e)
                    sleep(0.1)
                    break
                if buffer:
                    # check buffer 0 for expected packet size and if the buffer is big enough
                    msgsize = buffer[0]
                    if(msgsize < 6):
                        buffer.pop(0)
                    elif len(buffer) >= msgsize:
                        # check if end of packet matches msgsize
                        msgsizerev = buffer[msgsize - 1]
                        if (SYNRPC_MAX_MSGSIZE - msgsizerev) == msgsize:
                            msg = bytes(buffer[:msgsize])
                            if _tryExecMessage(buffer[1], msg):
                                buffer = buffer[msgsize:]
                            else:
                                buffer.pop(0)
                        else: # data missmatch, purge first byte and try again
                            buffer.pop(0)
                    else: # not enough data in yet, sleep a bit
                        # probably never happens because of lots and lots of queing in the os driver and all that
                        sleep(0.01)

    @staticmethod
    def _errmsgHandler(synrpcerror):
        print(synrpcerror)


_msgHandlers = { 0 : PacketHandler._errmsgHandler }


def _tryExecMessage(msgtype, msg):
    try:
        msg = _msgGenerators[msgtype](msg)
        if msg._type in _msgHandlers:
            try:         
                _msgHandlers[msg._type](msg)
            except Exception as e:
                print("Exception during handler: " + str(e))
            return True
        else:
            print("Warning -> Missing handler for message: " + str(type(msg)))
    except IndexError as e:
        print("Unknown message type: " + str(msgtype))
    except struct.error as e:
        print(e, " - buffer actual length: " + str(len(buffer)))
    except ValueError as e:
        print("Exception during message generation: " + str(e))
    return False


class SynRpcError(object):
    _type = 0
    _size = 32
    _header = int('ffff', 16) << 16 | 0 << 8 | 32
    _footer = SYNRPC_MAX_MSGSIZE - 32
    _packer = struct.Struct("<LB26sB")

    def __init__(self, buffer):
        data = SynRpcError._packer.unpack_from(buffer)
        if data[0] != SynRpcError._header:
            raise ValueError("header missmatch for SynRpcError")
        self.errtype = data[1]
        self.errmsg = data[2]

    def __str__(self):
        return "Type: {} Error: {}".format(_msgNames[self.errtype], self.errmsg)

    @staticmethod
    def _unserialize(buffer):
        return SynRpcError(buffer)


class commandMsg(object):
    """
Message fields:

 send general commands to motor controller
uint16_t command

"""
    #  turn all motors off
    MOTORS_OFF = 0
    #  turn all motors on
    MOTORS_ON = 1
    #  initialize all motors (turn on, reset position to zero)
    MOTORS_INIT = 2
    #  individual motor 1 commands
    MOTOR_1_OFF = 10
    MOTOR_1_ON = 11
    MOTOR_1_INIT = 12
    #  individual motor 2 commands
    MOTOR_2_OFF = 20
    MOTOR_2_ON = 21
    MOTOR_2_INIT = 22
    #  individual motor 3 commands
    MOTOR_3_OFF = 30
    MOTOR_3_ON = 31
    MOTOR_3_INIT = 32
    #  individual motor 4 commands
    MOTOR_4_OFF = 40
    MOTOR_4_ON = 41
    MOTOR_4_INIT = 42
    #  individual motor 5 commands
    MOTOR_5_OFF = 50
    MOTOR_5_ON = 51
    MOTOR_5_INIT = 52


    _size = 7
    _type = 1
    _sha1 = int('e218', 16)
    _header = int('e218', 16) << 16 | 1 << 8 | 7
    _footer = SYNRPC_MAX_MSGSIZE - 7
    _packer = struct.Struct("<LHB")

    def __init__(self, buffer=None):
        if buffer:
            self._data = commandMsg._packer.unpack_from(buffer)
            if self._data[0] != commandMsg._header:
                raise ValueError("header missmatch for commandMsg")
        else:
            self._data = [commandMsg._header]  + [0] + [commandMsg._footer]

    def _serialize(self):
        return commandMsg._packer.pack(*self._data)
    
    @staticmethod
    def _unserialize(buffer):
        return commandMsg(buffer)

    @property
    def command(self):
        return self._data[1]

    @command.setter
    def command(self, value):
        self._data[1] = value



class motorconfigMsg(object):
    """
Message fields:

 motor number to set configuration for 1 .. 5
 setting motor number 0 will return 5 messages with the current config of each motor
uint8_t motor
 set the motor direction 0 = normal
uint8_t reverse

"""


    _size = 7
    _type = 2
    _sha1 = int('70f2', 16)
    _header = int('70f2', 16) << 16 | 2 << 8 | 7
    _footer = SYNRPC_MAX_MSGSIZE - 7
    _packer = struct.Struct("<LBBB")

    def __init__(self, buffer=None):
        if buffer:
            self._data = motorconfigMsg._packer.unpack_from(buffer)
            if self._data[0] != motorconfigMsg._header:
                raise ValueError("header missmatch for motorconfigMsg")
        else:
            self._data = [motorconfigMsg._header]  + [0] + [0] + [motorconfigMsg._footer]

    def _serialize(self):
        return motorconfigMsg._packer.pack(*self._data)
    
    @staticmethod
    def _unserialize(buffer):
        return motorconfigMsg(buffer)

    @property
    def motor(self):
        return self._data[1]

    @motor.setter
    def motor(self, value):
        self._data[1] = value

    @property
    def reverse(self):
        return self._data[2]

    @reverse.setter
    def reverse(self, value):
        self._data[2] = value



class motorcontrolMsg(object):
    """
Message fields:

 message id send back to the host in status messages for identification when this command is currently run
 the id 0 has a special value in the motor status so can't be used it will be ignored and trigger an error message
uint32_t id
 set an absolute goal for the motor in steps.
 when the goal is reached the motor stops.
 if the direction is wrong the goal will still be accepted.
 if motor is not included in the mask bits, the value will be ignored
int32_t goal[5]
 set the speed at which each motor is supposed to move
 the value is measured in Hertz for the step generation
 a value of zero will stop the motor if the motor is also part of the mask
int16_t speed[5]
 mask the motors included in the command
 bit 0 .. 4 -> motor 1 to 5 are included in the speed list
 bit 8 .. 12 -> motor 1 to 5 are included in the goal command
uint16_t mask

"""


    _size = 41
    _type = 3
    _sha1 = int('4b93', 16)
    _header = int('4b93', 16) << 16 | 3 << 8 | 41
    _footer = SYNRPC_MAX_MSGSIZE - 41
    _packer = struct.Struct("<LL5l5hHB")

    def __init__(self, buffer=None):
        if buffer:
            self._data = motorcontrolMsg._packer.unpack_from(buffer)
            if self._data[0] != motorcontrolMsg._header:
                raise ValueError("header missmatch for motorcontrolMsg")
        else:
            self._data = [motorcontrolMsg._header]  + [0] + [0] * 5 + [0] * 5 + [0] + [motorcontrolMsg._footer]

    def _serialize(self):
        return motorcontrolMsg._packer.pack(*self._data)
    
    @staticmethod
    def _unserialize(buffer):
        return motorcontrolMsg(buffer)

    @property
    def id(self):
        return self._data[1]

    @id.setter
    def id(self, value):
        self._data[1] = value

    @property
    def goal(self):
        return _Array(self._data, 2, 7)

    @goal.setter
    def goal(self, value):
        if len(value) == 5:
            idx = 2
            for v in value:
                self._data[idx] = v
                idx += 1
        else:
            raise ValueError("Attempt to overwrite array with wrong length: {} Expected length: 5".format(len(value)))

    @property
    def speed(self):
        return _Array(self._data, 7, 12)

    @speed.setter
    def speed(self, value):
        if len(value) == 5:
            idx = 7
            for v in value:
                self._data[idx] = v
                idx += 1
        else:
            raise ValueError("Attempt to overwrite array with wrong length: {} Expected length: 5".format(len(value)))

    @property
    def mask(self):
        return self._data[12]

    @mask.setter
    def mask(self, value):
        self._data[12] = value



class motorstatusMsg(object):
    """
Message fields:

 the current command that is executed worked on
 a value of zero means there is no command being executed right now
 a status message is send every 100 milliseconds, when a command starts, or when the last command in the queue finished
uint32_t id
 the current motor position in steps
int32_t position[5]
 the current control goal
int32_t goal[5]
 the current motor speed
int16_t speed[5]
 bitmap of the last control message
uint16_t mask
 enabled or not
uint8_t enabled

"""


    _size = 62
    _type = 4
    _sha1 = int('e144', 16)
    _header = int('e144', 16) << 16 | 4 << 8 | 62
    _footer = SYNRPC_MAX_MSGSIZE - 62
    _packer = struct.Struct("<LL5l5l5hHBB")

    def __init__(self, buffer=None):
        if buffer:
            self._data = motorstatusMsg._packer.unpack_from(buffer)
            if self._data[0] != motorstatusMsg._header:
                raise ValueError("header missmatch for motorstatusMsg")
        else:
            self._data = [motorstatusMsg._header]  + [0] + [0] * 5 + [0] * 5 + [0] * 5 + [0] + [0] + [motorstatusMsg._footer]

    def _serialize(self):
        return motorstatusMsg._packer.pack(*self._data)
    
    @staticmethod
    def _unserialize(buffer):
        return motorstatusMsg(buffer)

    @property
    def id(self):
        return self._data[1]

    @id.setter
    def id(self, value):
        self._data[1] = value

    @property
    def position(self):
        return _Array(self._data, 2, 7)

    @position.setter
    def position(self, value):
        if len(value) == 5:
            idx = 2
            for v in value:
                self._data[idx] = v
                idx += 1
        else:
            raise ValueError("Attempt to overwrite array with wrong length: {} Expected length: 5".format(len(value)))

    @property
    def goal(self):
        return _Array(self._data, 7, 12)

    @goal.setter
    def goal(self, value):
        if len(value) == 5:
            idx = 7
            for v in value:
                self._data[idx] = v
                idx += 1
        else:
            raise ValueError("Attempt to overwrite array with wrong length: {} Expected length: 5".format(len(value)))

    @property
    def speed(self):
        return _Array(self._data, 12, 17)

    @speed.setter
    def speed(self, value):
        if len(value) == 5:
            idx = 12
            for v in value:
                self._data[idx] = v
                idx += 1
        else:
            raise ValueError("Attempt to overwrite array with wrong length: {} Expected length: 5".format(len(value)))

    @property
    def mask(self):
        return self._data[17]

    @mask.setter
    def mask(self, value):
        self._data[17] = value

    @property
    def enabled(self):
        return self._data[18]

    @enabled.setter
    def enabled(self, value):
        self._data[18] = value



class verboseMsg(object):
    """
Message fields:

 human readable messages
char message[55]

"""


    _size = 60
    _type = 5
    _sha1 = int('167c', 16)
    _header = int('167c', 16) << 16 | 5 << 8 | 60
    _footer = SYNRPC_MAX_MSGSIZE - 60
    _packer = struct.Struct("<L55sB")

    def __init__(self, buffer=None):
        if buffer:
            self._data = list(verboseMsg._packer.unpack_from(buffer))
            if self._data[0] != verboseMsg._header:
                raise ValueError("header missmatch for verboseMsg")
            # fix 0 terminated string ignored by python
            s = self._data[1].decode("ascii")
            self._data[1] = s[ : s.find("\x00")]
        else:
            self._data = [verboseMsg._header]  + [''] + [verboseMsg._footer]

    def _serialize(self):
        return verboseMsg._packer.pack(*self._data)
    
    @staticmethod
    def _unserialize(buffer):
        return verboseMsg(buffer)

    @property
    def message(self):
        return self._data[1]

    @message.setter
    def message(self, value):
        self._data[1] = value[:54]

_msgGenerators = [
    SynRpcError._unserialize,
    commandMsg._unserialize,
    motorconfigMsg._unserialize,
    motorcontrolMsg._unserialize,
    motorstatusMsg._unserialize,
    verboseMsg._unserialize,
]

_msgNames = [
    'SynRpcError',
    'commandMsg',
    'motorconfigMsg',
    'motorcontrolMsg',
    'motorstatusMsg',
    'verboseMsg',
]
