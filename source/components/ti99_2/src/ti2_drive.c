// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_drive.c
//      Purpose :   The disk drives on the Hexbus, as its HX5102 has them
//      Date :      18th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Devices 101-104 are the drives, 1 to 4, and 100 is the first one too. What is in each is a directory on the storage, made
//      when it is first written to, or a TI-99/4A's disk image (ti2_image.c). A file in a directory is a TIFILES file : a 128 byte
//      header, and then the sectors as they would be on a disk, with the name it has on the TI, so it can go to other emulators.
//
//      In here a file's name starts with its drive's number and a /, so 1/HELLO. _ReadFile, _WriteFile and _DeleteFile see which
//      sort it is.
//
//      A message has the device, the command, the number of the file (LUN), the record number, how much there is room for, and
//      data. The answer is data, and a status :
//
//      $00 Open        data : the record length (two bytes, low first, 0 for the file's
//                      own or 80), the attributes, the file name. Reply : the record
//                      length and a record number (0, or the count for append).
//                      Attributes : $C0 update, $80 output, $40 input, $00 append ;
//                      $20 relative, $10 fixed, $08 internal.
//                      No name is the catalogue : _CatalogFile
//      $01 Close       $02 Delete the open file (or $04 : not open)
//      $03 Read        the record (the record number for a relative file, else the next)
//      $04 Write       data : the record
//      $05 Restore     to the record number
//      $06 Delete      data : the file name
//      $07 End?        reply : $80 if there is no more to read. That is all that BASIC's EOF looks at.
//      $0C Verify      data : a record to compare with the next
//      $0E Catalog     (OPEN "HEXBUS.CA.10n",INPUT,DISPLAY,FIXED 80 : the computer opens it
//                      itself) : record n is a line of text about the drive's file n
//      $12 Read        a disk image's sectors (dskN.dsk), as the p-System reads them : data,
//                      the first sector and the count (two bytes each, low first) ; reply,
//                      the sectors (256 bytes each)
//      $13 Write       the same, data : the first sector, the count, then the sectors. (Not
//                      yet seen used : the form is guessed from $12's. With just 256 bytes of
//                      data, the record number is the sector.)
//      $19 Load        data : the file name ; reply : the program (no more than the buffer)
//      $1A Save        data : the file name, a zero, the program
//      $1B Save?       does the device save : yes
//      $1C Status      data : the file name ; reply : the home computer's status byte
//      $1D Verify      as Save, comparing
//      Anything else : $0D, not supported (the computer then does without).
//
//      Errors (the computer turns them into its own) : $02 bad attributes,
//      $03 file not found, $04 not open, $06 device error, $07 end of file, $08 record too
//      long, $09 write protected, $0B no room, $0C buffer too small, $0D not supported.
//      The drive answers at once : a real HX5102 took its time.
//
// *******************************************************************************************
// *******************************************************************************************

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>
#include "ti2_module.h"
#include "storage_module.h"

#define OK              (0x00)
#define E_ATTRIBUTES    (0x02)
#define E_NOTFOUND      (0x03)
#define E_NOTOPEN       (0x04)
#define E_DEVICE        (0x06)
#define E_EOF           (0x07)
#define E_TOOLONG       (0x08)
#define E_PROTECTED     (0x09)
#define E_NOROOM        (0x0B)
#define E_BUFFER        (0x0C)
#define E_UNSUPPORTED   (0x0D)

#define A_ACCESS        (0xC0)                                                      // The open attributes.
#define A_UPDATE        (0xC0)
#define A_OUTPUT        (0x80)
#define A_INPUT         (0x40)
#define A_APPEND        (0x00)
#define A_RELATIVE      (0x20)                                                      // (TI's comments say
#define A_FIXED         (0x10)                                                      // sequential and display : the
#define A_INTERNAL      (0x08)                                                      // code sets them as here.)

#define T_PROGRAM       (0x01)                                                      // TIFILES flags.
#define T_INTERNAL      (0x02)
#define T_PROTECTED     (0x08)
#define T_VARIABLE      (0x80)

#define TIFILES_HEADER  (128)
#define SECTOR          (256)
#define CATALOG_LENGTH  (38)
#define DIRECTORY_SECTORS (1440)                                                    // What a directory says it has
#define MAX_OPEN        (8)
#define LEAF_SIZE       (14)                                                        // A name in here, as below

typedef struct _OpenFile {
    bool used,dirty;
    uint8_t device,lun,attributes;
    char path[LEAF_SIZE];                                                  // On the storage.
    uint8_t flags,length;                                                           // TIFILES flags, record length.
    uint8_t *records;                                                               // count records of 256 bytes,
    uint8_t *lengths;                                                               // and their lengths.
    int count,capacity,position;
} OPENFILE;

static OPENFILE files[MAX_OPEN];
static char where[DRIVES + 1][MCH_NAME_SIZE];                                       // From 1
static bool isImage[DRIVES + 1];

const char *DRVWhere(int drive) { return where[drive]; }
bool DRVIsImage(int drive) { return isImage[drive]; }


// *******************************************************************************************
//
//                                      Names
//
// *******************************************************************************************

//
//      The drive (1-4) of a device code, 0 if it is not one.
//
static int _Drive(uint8_t device) {
    if (device == 100) return 1;
    return (device >= 101 && device <= 100 + DRIVES) ? device - 100 : 0;
}

//
//      A file's path on the storage, from its TI name (data, length) : false if bad. DSK.'s
//      volume name (before the last '.') is left out.
//
static bool _Path(int drive,const uint8_t *name,int length,char *path) {
    const uint8_t *dot = NULL;
    for (int i = 0;i < length;i++) if (name[i] == '.') dot = name + i;
    if (dot != NULL) { length -= (dot + 1 - name);name = dot + 1; }
    while (length > 0 && name[length-1] == ' ') length--;
    if (length < 1 || length > 10 || where[drive][0] == '\0') return false;
    char leaf[11];
    for (int i = 0;i < length;i++) {
        uint8_t c = name[i];
        if (c <= ' ' || c >= 0x7F) return false;
        if (strchr("/\\:*?\"<>|",c) != NULL && !isImage[drive]) return false;        // (A TI disk can have those.)
        leaf[i] = (char)c;
    }
    leaf[length] = '\0';
    snprintf(path,LEAF_SIZE,"%d/%s",drive,leaf);
    return true;
}

//
//      Make the drive's directory (and ours) if it is not there.
//
static void _MakeDirectory(int drive) {
    if (isImage[drive]) return;
    FSCreateDirectory("/software");FSCreateDirectory("/software/" MCH_NAME);
    FSCreateDirectory(where[drive]);
}

// *******************************************************************************************
//
//                                  Whole files (TIFILES)
//
// *******************************************************************************************

#define LEAF            (2)

static int _ImageDrive(const char *path) { return isImage[path[0] - '0'] ? path[0] - '0' : 0; }

//
//      Where one that isn't on an image is.
//
static char *_Full(const char *path) {
    static char full[MCH_NAME_SIZE + LEAF_SIZE];
    const char *directory = where[path[0] - '0'];
    snprintf(full,sizeof(full),"%s%s%s",directory,(strcmp(directory,"/") == 0) ? "" : "/",path + LEAF);
    return full;
}

//
//      Read a whole file : its bytes (malloc'd) and length, or NULL.
//
static uint8_t *_ReadFile(const char *path,int32_t *size) {
    const int image = _ImageDrive(path);
    if (image != 0) return IMGRead(image,path + LEAF,size);
    int32_t h = FSOpen(_Full(path));
    if (h < 0) return NULL;
    int32_t capacity = 4096,used = 0,n;
    uint8_t *data = malloc(capacity);
    while (data != NULL) {
        n = FSRead(h,data + used,capacity - used);
        if (n <= 0) break;
        used += n;
        if (used == capacity) {
            uint8_t *bigger = realloc(data,capacity *= 2);
            if (bigger == NULL) { free(data);data = NULL; } else data = bigger;
        }
    }
    FSClose(h);
    *size = used;
    return data;
}

//
//      Write a whole file : false if it could not be.
//
static bool _WriteFile(const char *path,const uint8_t *data,int32_t size) {
    const int image = _ImageDrive(path);
    if (image != 0) return IMGWrite(image,path + LEAF,data,size);
    if (FSCreate(_Full(path)) < 0) return false;
    int32_t h = FSOpen(_Full(path));
    if (h < 0) return false;
    bool good = FSWrite(h,(void *)data,size) == size;
    return FSClose(h) >= 0 && good;
}

static bool _DeleteFile(const char *path) {
    const int image = _ImageDrive(path);
    return (image != 0) ? IMGDelete(image,path + LEAF) : FSDelete(_Full(path)) >= 0;
}

//
//      A TIFILES header.
//
static void _Header(uint8_t *h,int sectors,uint8_t flags,uint8_t perSector,uint8_t eof,uint8_t length,int records) {
    memset(h,0,TIFILES_HEADER);
    memcpy(h,"\x07TIFILES",8);
    h[8] = sectors >> 8;h[9] = sectors & 0xFF;
    h[10] = flags;h[11] = perSector;h[12] = eof;h[13] = length;
    h[14] = records & 0xFF;h[15] = records >> 8;                                    // (Low byte first.)
}

//
//      The sectors a file has, with the one that describes it.
//
static int _Length(const uint8_t *h) { return ((h[8] << 8) | h[9]) + 1; }

//
//      Is it a TIFILES file : its header, else NULL.
//
static const uint8_t *_IsTIFILES(const uint8_t *data,int32_t size) {
    return (size >= TIFILES_HEADER && memcmp(data,"\x07TIFILES",8) == 0) ? data : NULL;
}

// *******************************************************************************************
//
//                                      Open files
//
// *******************************************************************************************

static OPENFILE *_Find(uint8_t device,uint8_t lun) {
    for (int i = 0;i < MAX_OPEN;i++)
        if (files[i].used && files[i].device == device && files[i].lun == lun) return files + i;
    return NULL;
}

static void _Free(OPENFILE *f) {
    free(f->records);free(f->lengths);
    memset(f,0,sizeof(*f));
}

//
//      Room for record n (records past the end made empty).
//
static bool _Room(OPENFILE *f,int n) {
    if (n >= 0x8000) return false;
    if (n >= f->capacity) {
        int capacity = f->capacity ? f->capacity : 16;
        while (capacity <= n) capacity *= 2;
        uint8_t *r = realloc(f->records,(size_t)capacity * SECTOR),*l = realloc(f->lengths,capacity);
        if (r != NULL) f->records = r;
        if (l != NULL) f->lengths = l;
        if (r == NULL || l == NULL) return false;
        f->capacity = capacity;
    }
    while (f->count <= n) {
        memset(f->records + (size_t)f->count * SECTOR,0,SECTOR);
        f->lengths[f->count] = (f->flags & T_VARIABLE) ? 0 : f->length;
        f->count++;
    }
    return true;
}

//
//      The records of a TIFILES data file into an open file.
//
static bool _Unpack(OPENFILE *f,const uint8_t *h,const uint8_t *body,int32_t bodySize) {
    int sectors = (h[8] << 8) | h[9];
    if ((int32_t)sectors * SECTOR > bodySize) sectors = bodySize / SECTOR;
    if (f->flags & T_VARIABLE) {
        for (int s = 0;s < sectors;s++) {
            const uint8_t *p = body + s * SECTOR;
            int i = 0;
            while (i < SECTOR && p[i] != 0xFF) {
                int n = p[i];
                if (i + 1 + n > SECTOR || !_Room(f,f->count)) return false;
                memcpy(f->records + (size_t)(f->count - 1) * SECTOR,p + i + 1,n);
                f->lengths[f->count - 1] = n;
                i += 1 + n;
            }
        }
    } else {
        int perSector = f->length ? SECTOR / f->length : 0;
        int records = h[14] | (h[15] << 8);
        if (perSector == 0) return false;
        if (records > sectors * perSector) records = sectors * perSector;
        for (int r = 0;r < records;r++) {
            if (!_Room(f,r)) return false;
            memcpy(f->records + (size_t)r * SECTOR,body + (r / perSector) * SECTOR + (r % perSector) * f->length,f->length);
        }
    }
    return true;
}

//
//      Write an open file back, as TIFILES.
//
static bool _Pack(OPENFILE *f) {
    int perSector = (f->flags & T_VARIABLE) ? 255 / (f->length + 1) : SECTOR / f->length;
    if (perSector < 1) perSector = 1;
    size_t room = TIFILES_HEADER + (size_t)(f->count + 1) * SECTOR;
    uint8_t *out = calloc(1,room);
    if (out == NULL) return false;
    uint8_t *body = out + TIFILES_HEADER;
    int sectors = 0,eof = 0;
    if (f->flags & T_VARIABLE) {
        int used = 0;
        for (int r = 0;r < f->count;r++) {
            int n = f->lengths[r];
            if (sectors == 0 || used + 1 + n > SECTOR - 1) {                        // A new sector (the old one ended).
                if (sectors > 0) body[(sectors - 1) * SECTOR + used] = 0xFF;
                sectors++;used = 0;
            }
            uint8_t *p = body + (sectors - 1) * SECTOR + used;
            p[0] = n;memcpy(p + 1,f->records + (size_t)r * SECTOR,n);
            used += 1 + n;
        }
        if (sectors > 0) { body[(sectors - 1) * SECTOR + used] = 0xFF;eof = used; }
        _Header(out,sectors,f->flags,perSector,eof,f->length,sectors);
    } else {
        for (int r = 0;r < f->count;r++)
            memcpy(body + (r / perSector) * SECTOR + (r % perSector) * f->length,f->records + (size_t)r * SECTOR,f->length);
        sectors = (f->count + perSector - 1) / perSector;
        _Header(out,sectors,f->flags,perSector,0,f->length,f->count);
    }
    bool good = _WriteFile(f->path,out,TIFILES_HEADER + sectors * SECTOR);
    free(out);
    return good;
}

// *******************************************************************************************
//
//                                      The commands
//
// *******************************************************************************************

static bool _CatalogFile(OPENFILE *f,int drive);

static int _Opened(OPENFILE *f,const HEXMESSAGE *m,uint8_t *reply,uint16_t *length) {
    f->used = true;f->device = m->device;f->lun = m->lun;f->attributes = m->data[2];
    f->position = ((f->attributes & A_ACCESS) == A_APPEND) ? f->count : 0;
    reply[0] = f->length;reply[1] = 0;
    reply[2] = f->position & 0xFF;reply[3] = f->position >> 8;
    *length = 4;
    return OK;
}

static int _Open(const HEXMESSAGE *m,int drive,uint8_t *reply,uint16_t *length) {
    if (m->dataLength < 3) return E_ATTRIBUTES;
    uint16_t lrl = m->data[0] | (m->data[1] << 8);
    uint8_t attributes = m->data[2];
    OPENFILE *f = _Find(m->device,m->lun);
    if (f != NULL) _Free(f);                                                        // (Its LUN : the computer closed it.)
    for (int i = 0;i < MAX_OPEN && f == NULL;i++) if (!files[i].used) f = files + i;
    if (f == NULL) return E_NOROOM;
    memset(f,0,sizeof(*f));
    const bool isCatalog = m->dataLength == 3 || (m->dataLength == 4 && m->data[3] == '.');
    if (isCatalog) {
        if ((attributes & A_ACCESS) != A_INPUT || !(attributes & A_INTERNAL) || (lrl != 0 && lrl != CATALOG_LENGTH)) return E_ATTRIBUTES;
        if (where[drive][0] == '\0') return E_DEVICE;
        if (!_CatalogFile(f,drive)) { _Free(f);return E_DEVICE; }
        return _Opened(f,m,reply,length);
    }
    if (!_Path(drive,m->data + 3,m->dataLength - 3,f->path)) return E_NOTFOUND;
    uint8_t access = attributes & A_ACCESS;
    uint8_t wanted = ((attributes & A_FIXED) ? 0 : T_VARIABLE) | ((attributes & A_INTERNAL) ? T_INTERNAL : 0);
    int32_t size;
    uint8_t *data = (access == A_OUTPUT) ? NULL : _ReadFile(f->path,&size);         // Output : a new file.
    if (lrl > 255 && (data != NULL || access != A_INPUT)) { free(data);return E_ATTRIBUTES; }
    if (data != NULL) {
        const uint8_t *h = _IsTIFILES(data,size);
        if (h == NULL || (h[10] & T_PROGRAM) || (h[10] & (T_VARIABLE | T_INTERNAL)) != wanted ||
                (lrl != 0 && lrl != h[13])) { free(data);return E_ATTRIBUTES; }
        if ((h[10] & T_PROTECTED) && access != A_INPUT) { free(data);return E_PROTECTED; }
        f->flags = h[10];f->length = h[13];
        bool good = _Unpack(f,h,data + TIFILES_HEADER,size - TIFILES_HEADER);
        free(data);
        if (!good) { _Free(f);return E_DEVICE; }
    } else {
        if (access == A_INPUT) return E_NOTFOUND;
        f->flags = wanted;f->length = lrl ? lrl : 80;
        f->dirty = true;                                                            // (Made, even if not written to.)
        _MakeDirectory(drive);
    }
    return _Opened(f,m,reply,length);
}

static int _Close(const HEXMESSAGE *m) {
    OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    bool good = !f->dirty || _Pack(f);
    _Free(f);
    return good ? OK : E_DEVICE;
}

//
//      The record a read or write is at : the record number (relative) or the next.
//
static int _Record(OPENFILE *f,const HEXMESSAGE *m) {
    return (f->attributes & A_RELATIVE) ? m->record : f->position;
}

static int _Read(const HEXMESSAGE *m,uint8_t *reply,uint16_t *length) {
    OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    if ((f->attributes & A_ACCESS) == A_OUTPUT || (f->attributes & A_ACCESS) == A_APPEND) return E_UNSUPPORTED;
    int r = _Record(f,m);
    if (r >= f->count) return E_EOF;
    int n = f->lengths[r];
    if (n > m->bufferLength) return E_BUFFER;
    memcpy(reply,f->records + (size_t)r * SECTOR,n);
    *length = n;
    f->position = r + 1;
    return OK;
}

static int _Write(const HEXMESSAGE *m) {
    OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    if ((f->attributes & A_ACCESS) == A_INPUT) return E_UNSUPPORTED;
    if (m->dataLength > f->length) return E_TOOLONG;
    int r = _Record(f,m);
    if (!_Room(f,r)) return E_NOROOM;
    uint8_t *p = f->records + (size_t)r * SECTOR;
    memset(p,0,SECTOR);
    memcpy(p,m->data,m->dataLength);
    f->lengths[r] = (f->flags & T_VARIABLE) ? m->dataLength : f->length;
    f->position = r + 1;f->dirty = true;
    return OK;
}

static int _Verify(const HEXMESSAGE *m) {
    OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    int r = _Record(f,m);
    if (r >= f->count) return E_EOF;
    f->position = r + 1;
    return (memcmp(f->records + (size_t)r * SECTOR,m->data,m->dataLength) == 0) ? OK : E_DEVICE;
}

static int _Restore(const HEXMESSAGE *m) {
    OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    f->position = m->record;
    return OK;
}

static int _AtEnd(const HEXMESSAGE *m,uint8_t *reply,uint16_t *length) {
    const OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    reply[0] = (f->position >= f->count) ? 0x80 : 0;*length = 1;
    return OK;
}

static int _DeleteOpen(const HEXMESSAGE *m) {
    OPENFILE *f = _Find(m->device,m->lun);
    if (f == NULL) return E_NOTOPEN;
    char path[LEAF_SIZE];
    strcpy(path,f->path);
    _Free(f);
    _DeleteFile(path);
    return OK;
}

static int _Delete(const HEXMESSAGE *m,int drive) {
    char path[LEAF_SIZE];
    if (!_Path(drive,m->data,m->dataLength,path)) return E_NOTFOUND;
    int32_t size;
    uint8_t *data = _ReadFile(path,&size);
    if (data == NULL) return E_NOTFOUND;
    const uint8_t *h = _IsTIFILES(data,size);
    bool protect = h != NULL && (h[10] & T_PROTECTED);
    free(data);
    if (protect) return E_PROTECTED;
    return _DeleteFile(path) ? OK : E_DEVICE;
}

//
//      Load : the program, if it fits the buffer.
//
static int _Load(const HEXMESSAGE *m,int drive,uint8_t *reply,uint16_t *length) {
    char path[LEAF_SIZE];
    if (!_Path(drive,m->data,m->dataLength,path)) return E_NOTFOUND;
    int32_t size;
    uint8_t *data = _ReadFile(path,&size);
    if (data == NULL) return E_NOTFOUND;
    const uint8_t *h = _IsTIFILES(data,size);
    if (h == NULL || (h[10] & T_PROGRAM) == 0) { free(data);return E_ATTRIBUTES; }
    int sectors = (h[8] << 8) | h[9];
    int32_t bytes = sectors * SECTOR - (h[12] ? SECTOR - h[12] : 0);                 // The last sector's used bytes.
    if (bytes > size - TIFILES_HEADER) bytes = size - TIFILES_HEADER;
    if (bytes < 0) bytes = 0;
    if (bytes > m->bufferLength) { free(data);return E_BUFFER; }
    memcpy(reply,data + TIFILES_HEADER,bytes);
    *length = (uint16_t)bytes;
    free(data);
    return OK;
}

//
//      Save (or verify) : the file name, a zero, the program.
//
static int _Save(const HEXMESSAGE *m,int drive,bool verify) {
    int n = 0;
    while (n < m->dataLength && m->data[n] != 0) n++;
    if (n >= m->dataLength) return E_ATTRIBUTES;
    char path[LEAF_SIZE];
    if (!_Path(drive,m->data,n,path)) return E_NOTFOUND;
    const uint8_t *program = m->data + n + 1;
    int32_t bytes = m->dataLength - n - 1;
    int32_t size;
    uint8_t *old = _ReadFile(path,&size);
    if (verify) {
        bool same = old != NULL && size >= TIFILES_HEADER + bytes && memcmp(old + TIFILES_HEADER,program,bytes) == 0;
        free(old);
        return same ? OK : E_DEVICE;
    }
    if (old != NULL) {
        const uint8_t *h = _IsTIFILES(old,size);
        bool protect = h != NULL && (h[10] & T_PROTECTED);
        free(old);
        if (protect) return E_PROTECTED;
    }
    int sectors = (bytes + SECTOR - 1) / SECTOR;
    uint8_t *out = calloc(1,TIFILES_HEADER + (size_t)sectors * SECTOR);
    if (out == NULL) return E_DEVICE;
    _Header(out,sectors,T_PROGRAM,0,bytes % SECTOR,0,0);
    memcpy(out + TIFILES_HEADER,program,bytes);
    _MakeDirectory(drive);
    bool good = _WriteFile(path,out,TIFILES_HEADER + sectors * SECTOR);
    free(out);
    return good ? OK : E_NOROOM;
}

//
//      The home computer's status byte for a file : $80 none, $40 protected, $10 internal,
//      $08 program, $04 variable, $01 at its end (open).
//
static int _Status(const HEXMESSAGE *m,int drive,uint8_t *reply,uint16_t *length) {
    uint8_t s = 0,flags = 0;
    char path[LEAF_SIZE];
    bool named = _Path(drive,m->data,m->dataLength,path);
    OPENFILE *f = _Find(m->device,m->lun);
    for (int i = 0;i < MAX_OPEN && f == NULL && named;i++)                          // (It is sent before it has
        if (files[i].used && strcmp(files[i].path,path) == 0) f = files + i;        // the LUN : the open file by name.)
    if (f != NULL) {
        flags = f->flags;
        if (f->position >= f->count) s |= 0x01;
    } else {
        int32_t size;
        uint8_t *data = named ? _ReadFile(path,&size) : NULL;
        const uint8_t *h = data ? _IsTIFILES(data,size) : NULL;
        if (h == NULL) s = 0x80; else flags = h[10];
        free(data);
    }
    if (flags & T_PROTECTED) s |= 0x40;
    if (flags & T_INTERNAL) s |= 0x10;
    if (flags & T_PROGRAM) s |= 0x08;
    if (flags & T_VARIABLE) s |= 0x04;
    reply[0] = s;*length = 1;
    return OK;
}

/**
 * @brief      The catalogue's file n : its name and TIFILES header.
 *
 * @return     False if there are no more. If it isn't a TI's file the header is all 0.
 */
static bool _Entry(int drive,int n,char *name,uint8_t *header) {
    if (isImage[drive]) return IMGEntry(drive,n,name,header);
    const int32_t d = where[drive][0] ? FSOpenDirectory(where[drive]) : -1;
    if (d < 0) return false;
    FSOBJECTINFO info;
    bool found = false;
    int32_t e;
    while (!found && ((e = FSReadDirectory(d,&info)) == 0 || e == FSERR_BADNAME)) {
        if (e != 0 || info.isDirectory || info.name[0] == '.') continue;
        if (strlen(info.name) <= 10) found = n-- == 0;                              // (One that long couldn't be one of ours.)
    }
    FSCloseDirectory(d);
    if (!found) return false;
    char path[LEAF_SIZE];
    snprintf(name,11,"%.10s",info.name);
    snprintf(path,sizeof(path),"%d/%s",drive,name);
    const int32_t h = FSOpen(_Full(path));
    const int32_t size = (h < 0) ? 0 : FSRead(h,header,TIFILES_HEADER);
    if (h >= 0) FSClose(h);
    if (_IsTIFILES(header,size) == NULL) memset(header,0,TIFILES_HEADER);
    return true;
}

/**
 * @brief      HEXBUS.CA.10n : a line of text for each file, "NAME       TYPE      SIZE". The computer wants as much as it asked for.
 */
static int _Catalog(const HEXMESSAGE *m,int drive,uint8_t *reply,uint16_t *length) {
    char name[11],type[16] = "?",line[64];
    uint8_t h[TIFILES_HEADER];
    if (!_Entry(drive,m->record,name,h)) return E_EOF;
    if (h[10] & T_PROGRAM) strcpy(type,"PROGRAM");
    else if (h[0] != 0) snprintf(type,sizeof(type),"%s/%s %d",(h[10] & T_INTERNAL) ? "INT" : "DIS",(h[10] & T_VARIABLE) ? "VAR" : "FIX",h[13]);
    snprintf(line,sizeof(line),"%-10.10s %-11s%4d%s",name,type,_Length(h),(h[10] & T_PROTECTED) ? " P" : "");
    const int size = strlen(line);
    *length = (m->bufferLength > 255) ? 255 : m->bufferLength;
    memset(reply,' ',*length);
    memcpy(reply,line,(size < *length) ? size : *length);
    return OK;
}

/**
 * @brief      A number, as BASIC keeps it : 8, and then an exponent of 100 and 7 digits of 0 to 99.
 */
static uint8_t *_Real(uint8_t *p,int n) {
    const int size = (n < 0) ? -n : n;
    memset(p,0,9);
    p[0] = 8;
    if (size >= 10000) { p[1] = 0x42;p[2] = size / 10000;p[3] = size / 100 % 100;p[4] = size % 100; }
    else if (size >= 100) { p[1] = 0x41;p[2] = size / 100;p[3] = size % 100; }
    else if (size > 0) { p[1] = 0x40;p[2] = size; }
    if (n < 0) { const int w = -((p[1] << 8) | p[2]);p[1] = w >> 8;p[2] = w; }
    return p + 9;
}

static bool _CatalogRecord(OPENFILE *f,const char *name,int nameLength,int a,int b,int c) {
    if (!_Room(f,f->count)) return false;
    uint8_t *p = f->records + (f->count - 1) * SECTOR;
    p[0] = nameLength;memcpy(p + 1,name,nameLength);
    _Real(_Real(_Real(p + 1 + nameLength,a),b),c);
    return true;
}

/**
 * @brief      A file with no name is the catalogue, as TI's own programs read it. Its records are the disk's name, 0, how many sectors it
 *             has and how many are left ; then each file's name, its sort (1 to 5, less than 0 if it is protected), its sectors and its
 *             records' length. The end is one whose name is a 0, which is what TI's look for. (BASIC can't read one with no name at all.)
 */
static bool _CatalogFile(OPENFILE *f,int drive) {
    char name[11] = "";
    uint8_t h[TIFILES_HEADER];
    int left = DIRECTORY_SECTORS,size = DIRECTORY_SECTORS;
    if (isImage[drive]) size = IMGDisk(drive,name,&left);
    else {
        const char *leaf = strrchr(where[drive],'/');
        snprintf(name,sizeof(name),"%.10s",(leaf == NULL) ? "" : leaf + 1);
        for (char *p = name;*p != '\0';p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
        char other[11];
        for (int n = 0;_Entry(drive,n,other,h);n++) left -= _Length(h);
        if (left < 0) left = 0;
    }
    f->flags = T_INTERNAL;f->length = CATALOG_LENGTH;
    if (!_CatalogRecord(f,name,strlen(name),0,size,left)) return false;
    for (int n = 0;_Entry(drive,n,name,h);n++) {
        const int sort = (h[10] & T_PROGRAM) ? 5 : 1 + ((h[10] & T_INTERNAL) ? 2 : 0) + ((h[10] & T_VARIABLE) ? 1 : 0);
        if (h[0] == 0) continue;
        if (!_CatalogRecord(f,name,strlen(name),(h[10] & T_PROTECTED) ? -sort : sort,_Length(h),(h[10] & T_PROGRAM) ? 0 : h[13])) return false;
    }
    return _CatalogRecord(f,"",1,0,0,0);
}

//
//      Sectors of the drive's disk image : $12 reads, $13 writes.
//
static int _Sectors(const HEXMESSAGE *m,int drive,bool write,uint8_t *reply,uint16_t *length) {
    if (!isImage[drive]) return E_NOTFOUND;
    uint32_t sector = m->record,count = 1;
    const uint8_t *data = m->data;
    if (m->dataLength >= 4 && !(write && m->dataLength == SECTOR)) {               // The sector and count given.
        sector = m->data[0] | (m->data[1] << 8);count = m->data[2] | (m->data[3] << 8);
        data += 4;
    }
    if (count == 0) return OK;
    if (write && (uint32_t)(m->data + m->dataLength - data) < count * SECTOR) return E_BUFFER;
    if (!write && m->bufferLength < count * SECTOR) return E_BUFFER;
    int32_t h = FSOpen(where[drive]);
    if (h < 0) return E_NOTFOUND;
    int result = OK;
    if (FSSeek(h,sector * SECTOR) < 0) result = E_DEVICE;
    else if (write) {
        if (FSWrite(h,(void *)data,count * SECTOR) != (int32_t)(count * SECTOR)) result = E_DEVICE;
    } else {
        if (FSRead(h,reply,count * SECTOR) != (int32_t)(count * SECTOR)) result = E_DEVICE;
        else *length = (uint16_t)(count * SECTOR);
    }
    FSClose(h);
    return result;
}

/**
 * @brief      A message on the Hexbus : if it is for a drive, do it.
 *
 * @param      m       The message
 * @param      reply   Its reply's data (up to 64K)
 * @param      length  The reply's data length
 *
 * @return     The status byte, or -1 if no drive has that device code.
 */
int DRVMessage(const HEXMESSAGE *m,uint8_t *reply,uint16_t *length) {
    int drive = _Drive(m->device);
    if (drive == 0) return -1;
    *length = 0;
    switch (m->command) {
        case 0x00: return _Open(m,drive,reply,length);
        case 0x01: return _Close(m);
        case 0x02: return _DeleteOpen(m);
        case 0x03: return _Read(m,reply,length);
        case 0x04: return _Write(m);
        case 0x05: return _Restore(m);
        case 0x06: return _Delete(m,drive);
        case 0x07: return _AtEnd(m,reply,length);
        case 0x0C: return _Verify(m);
        case 0x0E: return _Catalog(m,drive,reply,length);
        case 0x12: return _Sectors(m,drive,false,reply,length);
        case 0x13: return _Sectors(m,drive,true,reply,length);
        case 0x19: return _Load(m,drive,reply,length);
        case 0x1A: return _Save(m,drive,false);
        case 0x1B: return OK;
        case 0x1C: return _Status(m,drive,reply,length);
        case 0x1D: return _Save(m,drive,true);
    }
    return E_UNSUPPORTED;
}

/**
 * @brief      Put a disk in, or a directory, which doesn't have to be there yet. What is open is closed first.
 */
bool DRVInsert(int drive,const char *name) {
    DRVReset();
    char path[MCH_NAME_SIZE],was[MCH_NAME_SIZE];
    snprintf(path,sizeof(path),"%s",name);
    strcpy(was,where[drive]);
    const char *type = strrchr(path,'.');
    const bool wasImage = isImage[drive];
    strcpy(where[drive],path);
    isImage[drive] = type != NULL && strcasecmp(type,".dsk") == 0;
    if (!isImage[drive] || IMGIsThere(drive)) return true;
    strcpy(where[drive],was);isImage[drive] = wasImage;                             // The last one stays.
    return false;
}

/**
 * @brief      A reset : open files are written back and closed.
 */
void DRVReset(void) {
    for (int i = 0;i < MAX_OPEN;i++) {
        if (!files[i].used) continue;
        if (files[i].dirty) _Pack(files + i);
        _Free(files + i);
    }
}
