
/*
 --   ---------------------------------------------------------------------------
 --
 --      ISERVER  -  INMOS standard file server
 --
 --      filec.c
 --
 --      Primary file operations
 --
 --      Copyright (c) INMOS Ltd., 1988.
 --      All Rights Reserved.
 --
 --   ---------------------------------------------------------------------------
*/



#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

#if defined(darwin)||defined(linux)
#include <unistd.h>
#endif

#ifdef VMS
#include <unixio.h>
#endif

#include "inmos.h"
#include "iserver.h"
#include "pack.h"

 
EXTERN BOOL CocoPops;							   /*  for DEBUG  */
EXTERN BOOL VerboseSwitch;


EXTERN BYTE *Tbuf;

EXTERN VOID ResetTerminal();

PRIVATE BYTE DataBuffer[MAX_SLICE_LENGTH+1];
PRIVATE int Size;


/* The protocol reserves IDs 0, 1 and 2 for the standard streams. */
enum { FirstFileId = 3 };
PRIVATE FILE **OpenFiles;
PRIVATE size_t OpenFileSlots;
PRIVATE BOOL StandardStreamClosed[FirstFileId];

PRIVATE int32_t FreeFileId(void)
{
   for (size_t i = 0; i < OpenFileSlots; ++i)
      if (OpenFiles[i] == NULL)
         return (int32_t)(i + FirstFileId);

   size_t limit = (size_t)INT32_MAX - FirstFileId + 1;
   if (limit > SIZE_MAX / sizeof *OpenFiles)
      limit = SIZE_MAX / sizeof *OpenFiles;
   if (OpenFileSlots == limit)
      return -1;

   size_t slots = OpenFileSlots ? OpenFileSlots * 2 : 16;
   if (slots > limit)
      slots = limit;
   FILE **files = realloc(OpenFiles, slots * sizeof *files);
   if (files == NULL)
      return -1;

   int32_t id = (int32_t)(OpenFileSlots + FirstFileId);
   for (size_t i = OpenFileSlots; i < slots; ++i)
      files[i] = NULL;
   OpenFiles = files;
   OpenFileSlots = slots;
   return id;
}

PRIVATE FILE *FileForId(int32_t id)
{
   if (id < 0)
      return NULL;
   if (id < FirstFileId)
   {
      if (StandardStreamClosed[id])
         return NULL;
      return id == 0 ? stdin : id == 1 ? stdout : stderr;
   }

   size_t slot = (size_t)(id - FirstFileId);
   return slot < OpenFileSlots ? OpenFiles[slot] : NULL;
}

PUBLIC void SpCloseFiles(void)
{
   for (size_t i = 0; i < OpenFileSlots; ++i)
      if (OpenFiles[i] != NULL)
         fclose(OpenFiles[i]);
   free(OpenFiles);
   OpenFiles = NULL;
   OpenFileSlots = 0;
}

/* Return a protocol error before invoking stdio on an invalid stream. */
#define GET_STREAM(stream, id) do { \
   GET_INT32(id); \
   stream = FileForId(id); \
   if (stream == NULL) { \
      PUT_BYTE(SP_ERROR); \
      REPLY; \
   } \
} while (0)



/*
 *   SpOpen
 */

PUBLIC VOID SpOpen()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Name, Type, Mode;

   DEBUG(( "SP.OPEN" ));
   INIT_BUFFERS;

   Name = &DataBuffer[0];
   GET_SLICE( Size, Name ); *(Name+Size)=0; DEBUG(( "\"%s\"", Name ));
   
   GET_BYTE( Type ); DEBUG(( "type %d", Type ));
   GET_BYTE( Mode ); DEBUG(( "mode %d", Mode ));

   if ( strlen( (char *)Name ) == 0 )
      {
	 PUT_BYTE( SP_ERROR );
	 REPLY;
      }
   
   if ( ( Type != 1 ) && ( Type !=2 ) )
      {
	 PUT_BYTE( SP_ERROR );
	 REPLY;
      }

   if( Mode < 1 || Mode > 6 )
      {
	 PUT_BYTE( SP_ERROR );
	 REPLY;
      }

#ifdef SUN								   /*  fopen file modes  */
#define BINARY_1 "r"
#define BINARY_2 "w"
#define BINARY_3 "a"
#define BINARY_4 "r+"
#define BINARY_5 "w+"
#define BINARY_6 "a+"
#define TEXT_1 BINARY_1 
#define TEXT_2 BINARY_2 
#define TEXT_3 BINARY_3 
#define TEXT_4 BINARY_4 
#define TEXT_5 BINARY_5 
#define TEXT_6 BINARY_6 
#endif

#if defined(MSC) || defined(_WIN32)
#define BINARY_1 "rb"
#define BINARY_2 "wb"
#define BINARY_3 "ab"
#define BINARY_4 "r+b"
#define BINARY_5 "w+b"
#define BINARY_6 "a+b"
#define TEXT_1 "rt"
#define TEXT_2 "wt"
#define TEXT_3 "at"
#define TEXT_4 "r+t"
#define TEXT_5 "w+t"
#define TEXT_6 "a+t"
#endif

#ifdef HELIOS
#define BINARY_1 "rb"
#define BINARY_2 "wb"
#define BINARY_3 "ab"
#define BINARY_4 "r+b"
#define BINARY_5 "w+b"
#define BINARY_6 "a+b"
#define TEXT_1 "r"
#define TEXT_2 "w"
#define TEXT_3 "a"
#define TEXT_4 "r+"
#define TEXT_5 "w+"
#define TEXT_6 "a+"
#endif

#ifdef VMS
#define BINARY_1 "rb"
#define BINARY_2 "wb"
#define BINARY_3 "ab"
#define BINARY_4 "r+b"
#define BINARY_5 "w+b"
#define BINARY_6 "a+b"
#define TEXT_1 "rt"
#define TEXT_2 "wt"
#define TEXT_3 "at"
#define TEXT_4 "r+t"
#define TEXT_5 "w+t"
#define TEXT_6 "a+t"
#endif

   int32_t id = FreeFileId();
   if (id < 0)
   {
      PUT_BYTE(SP_ERROR);
      REPLY;
   }


   if( Type == 1 )
      switch( Mode )
	 {
	    case 1 : Fd = fopen( (char *)Name, BINARY_1 ); break;
	    case 2 : Fd = fopen( (char *)Name, BINARY_2 ); break;
	    case 3 : Fd = fopen( (char *)Name, BINARY_3 ); break;
	    case 4 : Fd = fopen( (char *)Name, BINARY_4 ); break;
	    case 5 : Fd = fopen( (char *)Name, BINARY_5 ); break;
	    case 6 : Fd = fopen( (char *)Name, BINARY_6 ); break;
	 }
   else
      switch( Mode )
	 {
	    case 1 : Fd = fopen( (char *)Name, TEXT_1 ); break;
	    case 2 : Fd = fopen( (char *)Name, TEXT_2 ); break;
	    case 3 : Fd = fopen( (char *)Name, TEXT_3 ); break;
	    case 4 : Fd = fopen( (char *)Name, TEXT_4 ); break;
	    case 5 : Fd = fopen( (char *)Name, TEXT_5 ); break;
	    case 6 : Fd = fopen( (char *)Name, TEXT_6 ); break;
	 }

   if( Fd == NULL )
      {
	 PUT_BYTE( SP_ERROR );
	 REPLY;
      }

   OpenFiles[id - FirstFileId] = Fd;
   PUT_BYTE( SP_SUCCESS );
   PUT_INT32( id );
   DEBUG(( "stream %d", (int)id ));
   REPLY;
}




/*
 *   SpClose
 */

PUBLIC VOID SpClose()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;

   DEBUG(( "SP.CLOSE" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));

   if (id < FirstFileId)
      StandardStreamClosed[id] = TRUE;
   else
      OpenFiles[id - FirstFileId] = NULL;

   if ( fclose( Fd ) == EOF )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
	 PUT_BYTE( SP_SUCCESS );
      }
   REPLY;
}




/*
 *   SpRead
 */

PUBLIC VOID SpRead()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Data;
   int Read;

   DEBUG(( "SP.READ" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));
#ifdef SUN
   if (Fd == stdin)
      ResetTerminal();
#endif

   GET_INT16( Size ); DEBUG(( "request %d", Size ));

   Data = &DataBuffer[0];
   Read = fread( Data, 1, Size, Fd );
   DEBUG(( "read %d", Read ));
   PUT_BYTE( SP_SUCCESS );
   PUT_SLICE( Read, Data );

   REPLY;   
}



/*
 *   SpWrite
 */

PUBLIC VOID SpWrite()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Data;
   int Written;
	 
   DEBUG(( "SP.WRITE" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));

   Data = &DataBuffer[0];
   GET_SLICE( Size, Data ); DEBUG(( "%d bytes", Size ));
   
#ifdef VMS
				 /*  VMS RMS generates a record for *each* item  */
   if ( fwrite( Data, Size, 1, Fd ) != 1 )
      Written = 0;
   else
      Written = Size;
#else
   Written = fwrite( Data, 1, Size, Fd );
#endif
   if ( Fd == stdout )
      fflush( stdout );
   DEBUG(( "wrote %d", Written ));
   PUT_BYTE( SP_SUCCESS );
   PUT_INT16( Written );
   REPLY;      
}




/*
 *   SpGetBlock
 */

PUBLIC VOID SpGetBlock()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Data;
   int Read;

   DEBUG(( "SP.GETBLOCK" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));
#ifdef SUN
   if (Fd == stdin)
      ResetTerminal();
#endif

   GET_INT16( Size ); DEBUG(( "request %d", Size ));

   Data = &DataBuffer[0];
   Read = fread( Data, 1, Size, Fd );
   DEBUG(( "read %d", Read ));
   PUT_BYTE( (Read == 0) ? SP_ERROR : SP_SUCCESS );
   PUT_SLICE( Read, Data );

   REPLY;   
}



/*
 *   SpPutBlock
 */

PUBLIC VOID SpPutBlock()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Data;
   int Written;
	 
   DEBUG(( "SP.PUTBLOCK" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));

   Data = &DataBuffer[0];
   GET_SLICE( Size, Data ); DEBUG(( "%d bytes", Size ));
   
#ifdef VMS
				 /*  VMS RMS generates a record for *each* item  */
   if ( fwrite( Data, Size, 1, Fd ) != 1 )
      Written = 0;
   else
      Written = Size;
#else
   Written = fwrite( Data, 1, Size, Fd );
#endif
   if ( Fd == stdout )
      fflush( stdout );
   DEBUG(( "wrote %d", Written ));
   PUT_BYTE( (Written == 0) ? SP_ERROR : SP_SUCCESS );
   PUT_INT16( Written );
   REPLY;      
}




/*
 *   SpGets
 */

PUBLIC VOID SpGets()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Data;

   DEBUG(( "SP.GETS" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));
#ifdef SUN
   if (Fd == stdin)
      ResetTerminal();
#endif
   GET_INT16( Size ); DEBUG(( "limit %d", Size ));

   Data = &DataBuffer[0];   
   while (fgets( (char *)Data, Size, Fd )==NULL)
        ;
/* MBH: fgets returns NULL if signal occurs; loop until data received */
#ifdef COMMENT
   if ( fgets( Data, Size, Fd ) == NULL )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else 
#endif /* COMMENT */
      {
	 Size = strlen( (char *)Data );
	 if( *(Data+Size-1) == '\n')
	    {
	       *(Data+Size) = 0;
	       --Size;
	    }
	 DEBUG(( "got %d", Size ));
	 PUT_BYTE( SP_SUCCESS );
	 PUT_SLICE( Size, Data );
      }
   REPLY;
}




/*
 *   SpPuts
 */

PUBLIC VOID SpPuts()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   BYTE *Data;

   DEBUG(( "SP.PUTS" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));

   Data = &DataBuffer[0];
   GET_SLICE( Size, Data ); DEBUG(( "%d bytes", Size ));

   *(Data+Size)=0;
   if ( fputs( (char *)Data, Fd ) == EOF )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
	 if( fputs( "\n", Fd ) == EOF )
	    {
	       PUT_BYTE( SP_ERROR );
	    }
	 else
	    {
	       PUT_BYTE( SP_SUCCESS );
	    }
      }
   REPLY;
}




/*
 *   SpFlush
 */

PUBLIC VOID SpFlush()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   
   DEBUG(( "SP.FLUSH" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));
   if( fflush( Fd ) == EOF )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
	 PUT_BYTE( SP_SUCCESS );
      }
   REPLY;
}




/*
 *   SpSeek
 */

PUBLIC VOID SpSeek()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   int32_t Offset;
   INT32 Origin;
   int origin;

   DEBUG(( "SP.SEEK" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));
   GET_INT32( Offset ); DEBUG(( "offset %lld", (long long)Offset ));
   GET_INT32( Origin ); DEBUG(( "origin %d", (int)Origin ));

   switch (Origin)
   {
      case 1: origin = SEEK_SET; break;
      case 2: origin = SEEK_CUR; break;
      case 3: origin = SEEK_END; break;
      default:
         PUT_BYTE(SP_ERROR);
         REPLY;
   }
#ifdef _WIN32
   if ( _fseeki64( Fd, Offset, origin ) )
#else
   if ( fseek( Fd, Offset, origin ) )
#endif
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
	 PUT_BYTE( SP_SUCCESS );
      }
   REPLY;
   
}




/*
 *   SpTell
 */

PUBLIC VOID SpTell()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   int64_t Position;

   DEBUG(( "SP.TELL" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));

#ifdef _WIN32
   Position = _ftelli64( Fd );
#else
   Position = ftell( Fd );
#endif
   if( Position < 0 || Position > INT32_MAX )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
	 PUT_BYTE( SP_SUCCESS );
	 int32_t position = (int32_t)Position;
	 PUT_INT32( position );
      }
   REPLY;
}




/*
 *   SpEof
 */

PUBLIC VOID SpEof()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;

   DEBUG(( "SP.EOF" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));
   if( feof( Fd ) )
      {
	 PUT_BYTE( SP_SUCCESS );
      }
   else
      {
	 PUT_BYTE( SP_ERROR );
      }
   REPLY;
}




/*
 *   SpError
 */

PUBLIC VOID SpError()
{
   BUFFER_DECLARATIONS;
   FILE *Fd;
   INT32 Errno;
   BYTE String[128];

   DEBUG(( "SP.ERROR" ));
   INIT_BUFFERS;

   int32_t id;
   GET_STREAM(Fd, id);
   DEBUG(( "stream %d", (int)id ));

   if( ferror(Fd) )
      {
	 PUT_BYTE( SP_SUCCESS );
	 Errno = errno;
	 DEBUG(( "errno %d", Errno ));
	 PUT_INT32( Errno );
#ifdef SUN
	 String[0] = 0;
#else
	 strcpy( &String[0], strerror(errno));
#endif
	 DEBUG(( "error \"%s\"", &String[0]));
	 Size = strlen( (char*)&String[0] );
	 PUT_SLICE( Size, &String[0] );
	 REPLY;
      }
   else
      {
	 PUT_BYTE( SP_ERROR );
	 REPLY;
      }
}




/*
 *   SpRemove
 */

PUBLIC VOID SpRemove()
{
   BUFFER_DECLARATIONS;
   BYTE *Name;

   DEBUG(( "SP.REMOVE" ));
   INIT_BUFFERS;

   Name = &DataBuffer[0];
   GET_SLICE( Size, Name ); DataBuffer[Size] = 0; DEBUG(( "\"%s\"", Name ));
   if ( *Name == 0 )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
#ifdef SUN
	 if( unlink( (char *)Name ) )
#else
	 if( remove( (char *)Name ) )
#endif
	    {
	       PUT_BYTE( SP_ERROR );
	    }
	 else
	    {
	       PUT_BYTE( SP_SUCCESS );
	    }
      }
   REPLY;
}



/*
 *   SpRename
 */

PUBLIC VOID SpRename()
{
   BUFFER_DECLARATIONS;
   BYTE *Oldname, *Newname;

   DEBUG(( "SP.RENAME" ));
   INIT_BUFFERS;
   Oldname = &DataBuffer[0];
   GET_SLICE( Size, Oldname ); *(Oldname+Size)=0; DEBUG(( "old \"%s\"", Oldname ));

   Newname = Oldname+Size+1;
   GET_SLICE( Size, Newname ); *(Newname+Size)=0; DEBUG(( "new \"%s\"", Newname ));

   if ( *Oldname == 0 )
      {
	 PUT_BYTE( SP_ERROR );
      }
   else
      {
	 if ( *Newname == 0 )
	    {
	       PUT_BYTE( SP_ERROR );
	    }
	  else
	    {
	       if( rename( (char *)Oldname, (char *)Newname ) )
		  {
		     PUT_BYTE( SP_ERROR );
		  }
	       else
		  {
		     PUT_BYTE( SP_SUCCESS );
		  }
	    }
      }
   REPLY;

}



/*
 *   Eof
 */

