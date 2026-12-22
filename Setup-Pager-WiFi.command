#!/usr/bin/env python3
import glob,os,termios,tty,select,time,sys,getpass

def exchange(fd,command,match,seconds):
    until=time.monotonic()+seconds
    data=b''
    sent=0
    while time.monotonic()<until:
        if time.monotonic()>sent:
            os.write(fd,command+b'\n')
            sent=time.monotonic()+(1 if command==b'PAGER?' else 60)
        if select.select([fd],[],[],0.25)[0]:
            data+=os.read(fd,1024)
            while b'\n' in data:
                line,data=data.split(b'\n',1)
                if line.startswith(match):
                    return line.strip().decode('ascii','replace')
    return ''

def main():
    ports=glob.glob('/dev/cu.wchusbserial*')
    if len(ports)!=1: sys.exit("Connect just the pager to the Core USB-C port and retry.")
    fd=os.open(ports[0],os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
    try:
        tty.setraw(fd)
        attr=termios.tcgetattr(fd)
        attr[4]=attr[5]=termios.B115200
        termios.tcsetattr(fd,termios.TCSANOW,attr)
        status=exchange(fd,b'PAGER?',b'PAGER119E ',10)
        if not status: sys.exit('Enhanced pager did not respond. Close other serial monitors and retry.')
        print('Pager Wi-Fi:',status.split(' ',1)[1])
        if '--status' in sys.argv: return
        print('Use a trusted 2.4 GHz network. The MeshCore TCP interface has no login.\nCredentials are stored on your pager. Press Ctrl-C to cancel.')
        ssid=input('Network name (SSID): ').encode()
        if not 1<=len(ssid)<=32 or b'\t' in ssid: sys.exit("Enter a network name of 1 to 32 bytes.")
        if not sys.stdin.isatty(): sys.exit("Open this tool in Terminal.")
        pwd=getpass.getpass('Wi-Fi password (hidden): ').encode()
        if not 8<=len(pwd)<=63 or b'\t' in pwd: sys.exit("Use a passphrase of 8 to 63 bytes.")
        if exchange(fd,b'PAGERSET '+ssid+b'\t'+pwd,b'PAGER ',5)!='PAGER RESTART':
            sys.exit("No setup confirmation. Check the pager before retrying.")
        print("Pager restarting. Checking connection...")
        time.sleep(4)
        for _ in range(10):
            status=exchange(fd,b'PAGER?',b'PAGER119E ',2)
            if status and '.' in status:
                print("Connected. MeshCore TCP endpoint:",status.split()[-1]+':5000')
                return
            time.sleep(1)
        print("Connection unconfirmed. Tap BOOT to check Wi-Fi and IP. Verify the network name and password if it keeps joining.")
    finally:
        os.close(fd)

if __name__=='__main__':
    try: main()
    except KeyboardInterrupt: print('Cancelled.')
