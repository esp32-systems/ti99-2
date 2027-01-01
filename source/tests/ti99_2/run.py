# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Check the CPU, the memory, the picture and what it costs, the keys, the cartridges, disks and tapes.
#       Date :      26th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py      It needs build/ti99_2 and a C compiler. The first part needs no ROMs : it makes some of its own, which are
#                           programs that look at the machine. The second part is TI-99/2 BASIC, and is left out if TI's ROMs aren't
#                           in build/roms/ti99-2.
#
# *******************************************************************************************
# *******************************************************************************************

import os,shutil,socket,struct,subprocess,sys,tempfile,time

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE,"../..")
BUILD = os.path.join(SOURCE,"../build")
PROGRAM = os.path.join(BUILD,"ti99_2")
NAMES = ["rom0000.u2a","rom2000.u12","rom4000a.u3","rom4000b.u2b"]
FRAME = 262 * 171                                                                           # In the CPU's clocks
wrong = 0

def Check(name,ok,why = ""):
    global wrong
    wrong += not ok
    print("{0:<56} {1} {2}".format(name,"ok" if ok else "WRONG","" if ok else why))

def Run(storage,frames,*options):
    dump,shot = [ os.path.join(storage,n) for n in ("dump","shot") ]
    out = subprocess.run([PROGRAM,"-storage",storage,"-headless","-speed","0","-frames",str(frames),"-dump",dump,"-screenshot",shot,"-text",*options],
                         stdout = subprocess.PIPE,stderr = subprocess.DEVNULL)
    if out.returncode != 0: print(out.stdout.decode("latin1"));sys.exit("It didn't run")
    data = open(shot,"rb").read()
    text = [ l[1:-1] for l in out.stdout.decode("latin1").split("\n") if l.startswith("|") ]
    return open(dump,"rb").read(),data[data.index(b"255\n") + 4:],text

# *******************************************************************************************
#
#                                   Part 1 : programs of our own
#
# *******************************************************************************************

SHAPES = bytes((n * 73 + (n >> 4) * 19 + 5) & 0xFF for n in range(1024))

PRELUDE = """
        data    >f000,Start,>f020,Ret,>f020,Ret,>f020,Ret,>f020,Ticked
Ret     rtwp
Ticked  inc     @>f040
        rtwp
VOn     li      r12,>e000
        sbo     7
        b       *r11
Start   limi    0
        clr     @>f040
"""

def Assemble(work,code,name = "t",at = "0"):
    asm,out = os.path.join(work,name + ".asm"),os.path.join(work,name + ".bin")
    with open(asm,"w") as f: f.write(code + "\n        end\n")
    r = subprocess.run([os.path.join(BUILD,"as9995"),"-o",out,"-a","{0}=0".format(at),asm],stdout = subprocess.PIPE,stderr = subprocess.STDOUT)
    if r.returncode != 0: sys.exit(r.stdout.decode())
    return open(out,"rb").read()

def Machine(work,code,banks = (bytes(0x2000),bytes(0x2000))):                                # Our own ROMs, the console's place
    data = Assemble(work,PRELUDE + code + "\nStop    jmp     Stop")
    if len(data) > 0x1C00: sys.exit("That program is too long")
    data = (data.ljust(0x1C00,b"\0") + SHAPES).ljust(0x4000,b"\0")
    folder = os.path.join(work,"systems/roms/ti99-2")
    os.makedirs(folder,exist_ok = True)
    for name,d in zip(NAMES,(data[:0x2000],data[0x2000:],*banks)): open(os.path.join(folder,name),"wb").write(d)

def Words(dump,at,count = 1): return struct.unpack(">{0}H".format(count),dump[at:at + count * 2])

def CPU(work):
    r = subprocess.run(["make","-s","-C",os.path.join(SOURCE,"shared/parts/tms9995/test")],stdout = subprocess.PIPE,stderr = subprocess.STDOUT)
    Check("The TMS9995 : " + r.stdout.decode().strip().split("\n")[-1],r.returncode == 0,r.stdout.decode()[-300:])

def Memory(work):
    places = (0x6000,0xDFFE,0xE000,0xEFFE,0xF0FA,0xF100,0xF7FE,0x1C00)
    code = "".join("        li r1,>{0:04x}\n        mov r1,@>{1:04x}\n".format(0x5500 + n,a) for n,a in enumerate(places))
    code += "".join("        mov @>{0:04x},@>{1:04x}\n".format(a,0xE100 + n * 2) for n,a in enumerate(places))
    code += "        li r12,>e000\n        mov @>4000,@>e110\n        sbo 0\n        mov @>4000,@>e112\n        sbz 0\n        mov @>4000,@>e114\n"
    Machine(work,code,(b"\x11" * 0x2000,b"\x22" * 0x2000))
    shape = struct.unpack(">H",SHAPES[:2])[0]
    for name,options,has in (("Memory",[],(1,1,1,1,1,0,0)),("without the 32K",["-no32k"],(0,0,1,1,1,0,0)),("with the CF40052's",["-bitmap"],(1,) * 7)):
        got = Words(Run(work,10,*options)[0],0xE100,11)
        want = tuple(0x5500 + n if h else 0xFFFF for n,h in enumerate(has)) + (shape,0x1111,0x2222,0x1111)
        Check(name,got == want,str([ hex(n) for n in got ]))

#
#       What the picture costs : a loop is counted for ten pictures, between two of its interrupts.
#
def Hold(work):
    for name,fill,on,held in (("off",0x41,0,0),("full",0x41,1,192 * 128),("empty",0xFF,1,192 * 2),("lines of 10",None,1,192 * 42)):
        code = "        li r1,>ec00\n        li r2,>{0:02x}00\n".format(0x41 if fill is None else fill)
        code += "Fill    movb r2,*r1+\n        ci r1,>ef00\n        jne Fill\n        clr @>ef00\n"
        if fill is None: code += "        li r1,>ec0a\n        seto r2\nEnds    movb r2,*r1\n        ai r1,32\n        ci r1,>ef00\n        jl Ends\n"
        if on: code += "        bl @VOn\n"
        code += """
        clr     r3
        limi    4
First   c       @>f040,@Two
        jne     First
Count   inc     r3                              ; The same each time
        c       @>f040,@Twelve
        jne     Count
        limi    0
        mov     r3,@>e100
        jmp     Stop
Two     data    2
Twelve  data    12"""
        Machine(work,code)
        got = Words(Run(work,30)[0],0xE100)[0]
        if held == 0: off = got;continue
        want = off * (FRAME - held) / FRAME
        Check("The picture holds the CPU : " + name,abs(got - want) < want * 0.004 + 2,"{0}, not {1:.0f}".format(got,want))

def Clock(work):                                                                            # The decrementer counts each 4 clocks
    code = """
        li      r12,>1ee0
        sbo     1
        limi    4
First   c       @>f040,@Two
        jne     First
        seto    @>fffa
More    c       @>f040,@Seven
        jne     More
        mov     @>fffa,@>e100
        jmp     Stop
Two     data    2
Seven   data    7"""
    Machine(work,code)
    got = 0xFFFF - Words(Run(work,30)[0],0xE100)[0]
    Check("Five pictures, by the CPU's own clock",abs(got - FRAME * 5 / 4) < 8,"{0}, not {1}".format(got,FRAME * 5 // 4))

#
#       The picture
#
def Picture(work):
    names = bytearray((n * 41 + (n >> 5) * 7) & 0x7F for n in range(768))
    for row in range(1,24,3): names[row * 32 + row] = 0x80 + row
    names[5 * 32] = 0xFF
    bits = bytes((n * 57 + (n >> 5) * 31) & 0xFF for n in range(0x1800))
    for isMap,controls in ((False,range(8)),(True,(0,1,3,5,7))):
        for control in controls:
            isBits = isMap and control & 1
            code = "        li r12,>e000\n"
            if isBits: code += "        li r1,>6000\n        li r2,>e000\nCopy    mov *r1+,*r2+\n        ci r1,>7000\n        jne Copy\n        li r1,>7100\n        li r2,>f100\nCopy2   mov *r1+,*r2+\n        ci r1,>7800\n        jne Copy2\n"
            else: code += "        li r1,>6000\n        li r2,>ec00\nCopy    mov *r1+,*r2+\n        ci r1,>6300\n        jne Copy\n"
            code += "        li r1,>{0:02x}00\n        movb r1,@>ef00\n        bl @VOn\n".format(control)
            Machine(work,code)
            open(os.path.join(work,"c.bin"),"wb").write(bits if isBits else bytes(names))
            dump,shot,_ = Run(work,10,"-cartridge","/c.bin",*(["-bitmap"] if isMap else []))
            ink,border = (control >> 2) & 1,(control >> 1) & 1
            paper = ink if control & 1 and not isMap else 1 - ink
            bad = 0
            for y in range(240):
                line = [ border ] * 320
                if 24 <= y < 216:
                    p = y - 24
                    ended = False
                    for x in range(32):
                        if isBits: d = dump[0xE000 + p * 32 + x] if not 0xF000 <= 0xE000 + p * 32 + x < 0xF0FC else 0
                        else:
                            c = names[(p >> 3) * 32 + x];ended = ended or c > 127
                            d = 0 if ended else SHAPES[c * 8 + (p & 7)]
                        for b in range(8): line[32 + x * 8 + b] = ink if d & (0x80 >> b) else paper
                if isBits and 24 + 128 <= y < 24 + 136: continue                            # The CPU has its own RAM there
                want = b"".join((b"\xff" if p else b"\0") * 9 for p in line)
                bad += shot[y * 3 * 3840 + 480:][:2880] != want
            Check("The picture{0}, control {1}".format(", CF40052" if isMap else "",control),bad == 0,"{0} lines".format(bad))
    Machine(work,"        clr @>ef00")
    shot = Run(work,10)[1]
    Check("It is white while it is off",all(shot[y * 3840 + 480:][:2880] == b"\xff" * 2880 for y in range(0,720,7)))

#
#       The keys. The program copies all six rows, again and again.
#
def Link(work,*options):
    sys.path.insert(0,os.path.join(SOURCE,"scripts"))
    import control
    with socket.socket() as s: s.bind(("127.0.0.1",0));port = str(s.getsockname()[1])
    p = subprocess.Popen([PROGRAM,"-storage",work,"-headless","-control",port,*options],stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL)
    for _ in range(100):
        time.sleep(0.1)
        try: return p,control.Link("tcp:127.0.0.1:" + port),control
        except (OSError,control.ControlError): pass
    p.terminate();sys.exit("It can't be controlled")

def Keyboard(work):
    code = """
Scan    li      r12,>e000
        li      r2,>fe00                        ; One row is 0. (The first is the bank too)
        clr     r3
Row     ldcr    r2,6
        stcr    r4,8
        movb    r4,@>e100(r3)
        ori     r2,>0080
        sla     r2,1
        inc     r3
        ci      r3,6
        jne     Row
        jmp     Scan"""
    Machine(work,code)
    rows = [ "87654321","iuytrewq","0ohfdsa ".replace(" ","") ,"pkjgcxz","=l;/.,nmbv" ]
    p,link,control = Link(work)
    try:
        def Seen(): time.sleep(0.12);return control.ReadMemory(link,0xE100,6)
        link.Command("KEYS","0");idle = Seen()
        Check("With no keys",idle == b"\xff" * 6,idle.hex())
        seen = {}
        for key in "1234567890qwertyuiopasdfghjklzxcvbnm=;,./":
            link.Command("KEYS","0",control.Hex(bytes([ control.KEYS[key] ])));got = Seen()
            down = [ (r,b) for r in range(6) for b in range(8) if not got[r] & (1 << b) ]
            if len(down) == 1: seen[down[0]] = key
        Check("41 keys, each on a line of its own",len(seen) == 41,str(seen))
        Check("The row of numbers",[ seen.get((0,7 - n)) for n in range(8) ] == list("12345678") or [ seen.get((0,n)) for n in range(8) ] == list("12345678"),str(seen))
        link.Command("KEYS","0")
    finally: link.Close();p.terminate();p.wait()

# *******************************************************************************************
#
#                                    Part 2 : TI-99/2 BASIC
#
# *******************************************************************************************

def Basic(work,frames,text,*options): return Run(work,frames,"-boot","1","-type","\\p\\p" + text,*options)[2]

def BASIC(work):
    screen = Basic(work,1500,'PRINT 6*7;SQR(2)\\n\\p',"-no32k")
    Check("TI-99/2 BASIC",any(" 42  1.414213562" in l for l in screen),str(screen))
    text = 'PRINT "ABCDEFGHIJKLMNOPQRSTUVWXYZ"\\nPRINT "0123456789!@#$%^&*()+-=:;<"\\nPRINT ">,./[]{}?_~|\'\\\\`"\\n'
    screen = Basic(work,3000,text)
    Check("Typing every character",all(any(l.startswith("  " + s) for l in screen) for s in ("ABCDEFGHIJKLMNOPQRSTUVWXYZ","0123456789!@#$%^&*()+-=:;<",">,./[]{}?_~|'")),str(screen))

#
#       A cartridge's program is run when the TI is turned on, and devices in it are found by their names.
#
def Cartridges(work):
    code = """
        aorg    >6000
        data    >aa01,List,0,0
List    data    0,Go
Go      li      r1,>1234
        mov     r1,@>e800
        jmp     $
        end"""
    open(os.path.join(work,"c.bin"),"wb").write(Assemble(work,code,"c",">6000"))
    got = Words(Run(work,300,"-cartridge","/c.bin")[0],0xE800)[0]
    Check("A cartridge's program",got == 0x1234,hex(got))

def BASICDisks(work):
    save = '10 OPEN #1:"HEXBUS.101.DATA",OUTPUT\\n20 FOR I=1 TO 20\\n30 PRINT #1:"LINE";I\\n40 NEXT I\\n50 CLOSE #1\\n60 PRINT "WRITTEN"\\nSAVE HEXBUS.101.PROG\\n\\pRUN\\n'
    load = 'OLD HEXBUS.101.PROG\\n\\p\\p10 OPEN #1:"HEXBUS.101.DATA",INPUT\\n30 INPUT #1:A$\\n60 PRINT A$\\nRUN\\n'
    end = '10 OPEN #1:"HEXBUS.101.DATA",INPUT\\n20 IF EOF(1) THEN 60\\n30 INPUT #1:A$\\n40 I=I+1\\n50 GOTO 20\\n60 PRINT "READ";I\\nRUN\\n'
    listed = '10 OPEN #1:"HEXBUS.101.",INPUT,INTERNAL,FIXED 38\\n20 INPUT #1:A$,A,B,C\\n30 PRINT A$;A;B;C\\n40 IF ASC(A$)<>0 THEN 20\\nRUN\\n'
    for where in ("d","e.dsk"):
        if where.endswith("dsk"): open(os.path.join(work,where),"wb").write(Blank("BASIC"))
        else: os.makedirs(os.path.join(work,where))
        first,second,third,fourth = [ Basic(work,n,t,"-disk1","/" + where) for n,t in ((4500,save),(4000,load),(4000,end),(4000,listed)) ]
        Check("Files written and read, on " + where,any("WRITTEN" in l for l in first) and any("LINE 20" in l for l in second),str(first) + str(second))
        Check("The end of a file",any("READ 20" in l for l in third),str(third))
        Check("The catalogue",any("DATA 2  2  80" in l for l in fourth) and any("PROG 5  2  0" in l for l in fourth),str(fourth))
    data = open(os.path.join(work,"d/PROG"),"rb").read()
    Check("They are TIFILES files",data[:8] == b"\x07TIFILES",data[:8].hex())

def Blank(name,sectors = 360):                                                              # A disk with nothing on it
    disk = bytearray(sectors * 256)
    disk[:20] = name.ljust(10).encode() + struct.pack(">H",sectors) + bytes([ 9 ]) + b"DSK\x20\x28\x01\x01"
    disk[56] = 3
    for n in range(sectors // 8,200): disk[56 + n] = 0xFF
    return bytes(disk)

def BASICTapes(work):
    for how in ([],["-slow"],["-turbo"]):
        name = os.path.join(work,"t.wav")
        open(name,"wb").write(b"RIFF" + struct.pack("<I",36) + b"WAVEfmt " + struct.pack("<IHHIIHH",16,1,1,44100,44100,1,8) + b"data" + struct.pack("<I",0))
        p = Basic(work,3600,'10 PRINT "FROM A TAPE"\\nSAVE CS1\\n\\p\\n\\p\\n' + "\\p" * 24,"-tape","/t.wav",*how)
        size = os.path.getsize(name)
        q = Basic(work,4500,"OLD CS1\\n\\p\\n\\p\\n" + "\\p" * 24 + "\\n\\pRUN\\n","-tape","/t.wav",*how)
        Check("SAVE CS1 and OLD CS1" + (", {0}".format(how[0]) if how else ""),size > 50000 and any("FROM A TAPE" in l for l in q),"{0} bytes {1} {2}".format(size,p,q))

if __name__ == "__main__":
    os.environ.update(SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
    subprocess.run(["make","-s","-C",os.path.join(SOURCE,"scripts/as9995")],check = True)
    parts = [ CPU,Memory,Hold,Clock,Picture,Keyboard ]
    if all(os.path.exists(os.path.join(BUILD,"roms/ti99-2",n)) for n in NAMES): parts += [ BASIC,Cartridges,BASICDisks,BASICTapes ]
    else: print("TI's ROMs aren't there : BASIC's tests are left out")
    for part in parts:
        if len(sys.argv) > 1 and part.__name__ not in sys.argv[1:]: continue
        with tempfile.TemporaryDirectory(dir = os.environ.get("TESTDIR")) as work:
            if part.__name__ in ("BASIC","Cartridges","BASICDisks","BASICTapes"): shutil.copytree(os.path.join(BUILD,"roms/ti99-2"),os.path.join(work,"systems/roms/ti99-2"))
            part(work)
    print("{0} wrong".format(wrong))
    sys.exit(wrong != 0)
