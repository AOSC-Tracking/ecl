/* -- imports ------------------------------------------------------- */

#include <ecl/ecl.h>
#include <ecl/ecl-inl.h>
#include <ecl/internal.h>
#include <ecl/external.h>
#include <ecl/bytecodes.h>

cl_index
not_implemented_byte8(cl_object strm, unsigned char *c, cl_index n)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
  return 0;
}

static cl_index
not_implemented_vector(cl_object strm, cl_object data, cl_index start, cl_index end)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
  return 0;
}

static void
not_implemented_writer(cl_object strm, cl_object c)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
}

static void
not_implemented_option(cl_object strm)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
}

static cl_object
not_implemented_setter(cl_object strm, cl_object val)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
}

static cl_object
not_implemented_reader(cl_object strm)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
  return ECL_NIL;
}

static int
not_implemented_reader_raw(cl_object strm)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
  return 0;
}

static int
not_implemented_writer_raw(cl_object strm, int c)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
  return 0;
}

static void
not_implemented_unread_raw(cl_object strm, int c)
{
  ecl_ferror(ECL_EX_NIY, ECL_NIL, ECL_NIL);
}

struct ecl_file_ops stub_io_ops = {
  /* Used to implement encodings */
  .write_byte8   = not_implemented_byte8,
  .read_byte8    = not_implemented_byte8,
  /* Binary I/O */
  .write_byte    = not_implemented_writer,
  .read_byte     = not_implemented_reader,
  /* String I/O */
  .read_char     = not_implemented_reader_raw,
  .write_char    = not_implemented_writer_raw,
  .unread_char   = not_implemented_unread_raw,
  .peek_char     = not_implemented_reader_raw,
  /* Used to implement r/w sequence */
  .read_vector   = not_implemented_vector,
  .write_vector  = not_implemented_vector,
  /* Stream operations */
  .listen        = not_implemented_reader_raw,
  .clear_input   = not_implemented_option,
  .clear_output  = not_implemented_option,
  .finish_output = not_implemented_option,
  .force_output  = not_implemented_option,
  /* Stream appraisal */
  .input_p       = not_implemented_reader_raw,
  .output_p      = not_implemented_reader_raw,
  .interactive_p = not_implemented_reader_raw,
  .element_type  = not_implemented_reader,
  /* Cursor operations */
  .length        = not_implemented_reader,
  .get_position  = not_implemented_reader,
  .set_position  = not_implemented_setter,
  .string_length = not_implemented_setter,
  .column        = not_implemented_reader_raw,
  /* File stream readers */
  .pathname      = not_implemented_reader,
  .truename      = not_implemented_reader,
  /* Closing the stream (generic_close replaces the dispatch table) */
  .close         = not_implemented_reader,
};

cl_object
ecl_make_stub_stream(void)
{
  cl_object strm = ecl_alloc_stream();
  strm->stream.ops = &stub_io_ops;
  strm->stream.mode = ecl_smm_other;
  return strm;
}

static int
nucl_read_char(cl_object strm)
{
  return 'X';
}


static int
nucl_write_char(cl_object strm, ecl_character c)
{
  printf("Character: %c\n", c);
  return c;
}

cl_object
ecl_make_nucl_stream(void)
{
  cl_object strm = ecl_alloc_stream();
  strm->d.t = t_stream;         /* hum */
  struct ecl_file_ops *ops = ecl_duplicate_dispatch_table(&stub_io_ops);
  ops->read_char = nucl_read_char;
  ops->write_char = nucl_write_char;
  strm->stream.ops = ops;
  strm->stream.mode = ecl_smm_other;
  return strm;
}
