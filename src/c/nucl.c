
/* -- imports ------------------------------------------------------- */

#include <ecl/ecl.h>
#include <ecl/ecl-inl.h>
#include <ecl/internal.h>
#include <ecl/external.h>
#include <ecl/bytecodes.h>
#include <string.h>             /* for nucl_strcmp */

ecl_def_constant(ecl_ct_resume_tag, ECL_NIL, "RESUME-TAG", 10);

cl_object nucl_extinguisher(int narg, cl_object condition) {
  printf("Uh oh, congratulations, you've landed in the debugger!\n");
  printf("That means, that none of the other handlers decided to act.\n");
  printf("- Can I print the condition? Well... %p\n", condition);
  printf("- Can you issue commands to _the debugger_? Um, no...\n");
  printf("- Is it still a debugger in that case? Well... maybe?\n\n");
  ecl_frame_ptr fr = frs_sch(ecl_ct_resume_tag);
  if (!fr) {
    printf("Poor unfortunate soul, there are no restarts available.\n");
    printf("For no better way to handle this, I'll just decline!\n");
    return ECL_NIL;
  }
  printf("Luckily for you, brave soul, I've found the RESUME tag.\n");
  printf("This probably means that it will be automatically mended.\n");
  ecl_escape(ecl_ct_resume_tag);
}

cl_object nucl_flamethrower(int narg) {
  printf(">>> nucl_flamethrower: throwing a flame!\n");
  ecl_signal(ECL_NIL, ECL_T, ECL_NIL);
  printf("<<< nucl_flamethrower: signal declined\n");
  return ECL_NIL;
}

cl_object nucl_mirror(int narg, cl_object element) {
  const cl_env_ptr the_env = ecl_process_env();
  printf(">>> nucl_mirror: %li!\n", ecl_fixnum(element));
  ecl_return1(the_env, element);
}

ecl_def_function(_nucl_flamethrower, nucl_flamethrower, static, const);
ecl_def_function(_nucl_extinguisher, nucl_extinguisher, static, const);
ecl_def_function(_nucl_mirror, nucl_mirror, static, const);

/* : smoke_bytecodes NOP POP CALL 1 POP CALL 0 EXIT ; */
/* _nucl_flamethrower 42 _nucl_mirror smoke_bytecodes */

static cl_opcode program [] = {
  OP_NOP,
  OP_POP,
  OP_CALL,
  1,
  OP_POP,                       /* reg0 = _nucl_flamethrower */
  OP_CALL,
  0,
  OP_EXIT
};

void smoke_bytecodes (void)
{
  const cl_env_ptr the_env = ecl_process_env();
  struct ecl_bytecodes aux_codes[1];
  struct ecl_stack_frame aux_frame[1];
  cl_object f = ecl_cast_ptr(cl_object,aux_frame);
  cl_object o = ecl_cast_ptr(cl_object,aux_codes);
  ecl_stack_frame_open(the_env, f, 3);
  ecl_stack_frame_push(f, _nucl_flamethrower);
  ecl_stack_frame_push(f, ecl_make_fixnum(42));
  ecl_stack_frame_push(f, _nucl_mirror);
  o->bytecodes.t = t_bytecodes;
  o->bytecodes.name = ECL_NIL;
  o->bytecodes.definition = ECL_NIL;
  o->bytecodes.code_size = 2;
  o->bytecodes.code = ecl_cast_ptr(char*,program);
  o->bytecodes.data = ECL_NIL;
  o->bytecodes.flex = ECL_NIL;
  o->bytecodes.nlcl = ecl_make_fixnum(0);
  ecl_interpret(f, ECL_NIL, o);
  ecl_stack_frame_close(f);
}

void nucl_test (void)
{
  cl_env_ptr the_env = ecl_core.first_env;
  printf("\n[:handler t :restart t] -----------------------\n");
  ECL_CATCH_BEGIN(the_env, ecl_ct_resume_tag); {
    ecl_call_with_handler(_nucl_extinguisher, _nucl_flamethrower);
  } ECL_CATCH_END;
  printf("-----------------------------------------------\n\n");

  printf("\n[:handler t :restart nil] ---------------------\n");
  ecl_call_with_handler(_nucl_extinguisher, _nucl_flamethrower);
  printf("-----------------------------------------------\n\n");

  printf("\n[:handler nil] --------------------------------\n");
  nucl_flamethrower(0);
  printf("-----------------------------------------------\n\n");

  cl_object handlers = ecl_cons_stack(_nucl_extinguisher, ECL_NIL);
  ECL_SETQ(the_env, ECL_SIGNAL_HANDLERS, handlers);

  printf("\n[:bytecodes t] --------------------------------\n");
  smoke_bytecodes();
  printf("-----------------------------------------------\n\n");
}


/* -- Allocators ------------------------------------------------------------ */

cl_object
nucl_alloc_base_string(cl_index s)
{
  cl_object x = ecl_alloc_compact_object(t_base_string, s+1);
  x->base_string.self = ECL_COMPACT_OBJECT_EXTRA(x);
  x->base_string.self[s] = '\0';
  x->base_string.elttype = ecl_aet_bc;
  x->base_string.flags = 0; /* no fill pointer, not adjustable */
  x->base_string.displaced = ECL_NIL;
  x->base_string.dim = x->base_string.fillp = s;
  return x;
}

cl_object
nucl_alloc_symbol(cl_object name, cl_object value)
{
  cl_object x = ecl_alloc_object(t_symbol);
  x->symbol.name = name;
  x->symbol.cname = ECL_NIL;
#ifdef ECL_THREADS
  x->symbol.binding = ECL_MISSING_SPECIAL_BINDING;
#endif
  ECL_SET(x,value);
  ECL_FMAKUNBOUND(x);
  x->symbol.undef_entry = NULL; /* ecl_undefined_function_entry */
  x->symbol.macfun = ECL_NIL;
  x->symbol.sfdef = ECL_NIL;
  x->symbol.plist = ECL_NIL;
  x->symbol.hpack = ECL_NIL;
  x->symbol.stype = ecl_stp_ordinary;
#ifdef NUCL
  /* Rethink finalization(!) */
  ecl_set_finalizer_unprotected(x, ECL_T);
#endif
  return x;
}

cl_object
nucl_alloc_readtable(void) {
  cl_object rtable = ecl_alloc_object(t_readtable);
  struct ecl_readtable_entry *rtab = (struct ecl_readtable_entry *)
    ecl_alloc(RTABSIZE * sizeof(struct ecl_readtable_entry));
  rtable->readtable.locked = 0;
  rtable->readtable.read_case = ecl_case_preserve; /* enum ecl_readtable_case */
  rtable->readtable.table = rtab;
  for (int i = 0;  i < RTABSIZE;  i++) {
    rtab[i].syntax_type = cat_constituent; /* enum ecl_chattrib */
    rtab[i].dispatch = ECL_NIL;
  }
#ifdef ECL_UNICODE
  rtable->readtable.hash = ECL_NIL;
#endif
  return rtable;
}

/* -- Special variables ----------------------------------------------------- */
#define DEFINE_SPECIAL(var,name,value)                                  \
  static cl_object var =                                                \
    ecl_cast_ptr(cl_object, &ecl_constexpr_symbol(ecl_stp_special, name, value))


/* -- Stack manipulation ---------------------------------------------------  */

DEFINE_SPECIAL(nucl_fp, "*FP*", ECL_NIL); /* stack frame */

static struct ecl_stack_frame nucl_frames[64];
static cl_index sfi = 0;
cl_object
open_nucl_frame(void) {
  const cl_env_ptr the_env = ecl_process_env();
  if(sfi==64) ecl_internal_error("Stack frame overflow :3");
  cl_object f = ecl_cast_ptr(cl_object, &nucl_frames[sfi++]);
  ecl_stack_frame_open(the_env, f, 0);
  ecl_bds_bind(the_env, nucl_fp, f);
  return f;
}

void
close_nucl_frame(void) {
  const cl_env_ptr the_env = ecl_process_env();
  if(sfi==0) ecl_internal_error("Stack frame underflow :3");
  cl_object f = ECL_SYM_VAL(the_env, nucl_fp);
  ecl_bds_unwind1(the_env);
  ecl_stack_frame_close(f);
  sfi--;
}

static cl_object
nucl_stack_frame(void)
{
  const cl_env_ptr the_env = ecl_process_env();
  return ECL_SYM_VAL(the_env, nucl_fp);
}

static cl_index
nucl_frame_size(cl_object fp)
{
  return fp->frame.sp - fp->frame.base;
}

static cl_index
nucl_stack_size(void)
{
  return nucl_frame_size(nucl_stack_frame());
}

static cl_object
nucl_stack_push(cl_object object)
{
  cl_object frame = nucl_stack_frame();
  ecl_stack_frame_push(frame, object);
  return object;
}

static cl_object
nucl_stack_pop(void)
{
  cl_object frame = nucl_stack_frame();
  return ecl_stack_frame_pop(frame);
}

/* FIXME these functions work as expected, but if we use nucl_write_object, it
   calls in turn si_nucl_write using ecl_return1 that changes values vector. */
static cl_object
nucl_stack_from_values(void)
{
  cl_object frame = nucl_stack_frame();
  ecl_stack_frame_push_values(frame);
}

static cl_object
nucl_stack_into_values(void)
{
  cl_object frame = nucl_stack_frame();
  ecl_stack_frame_pop_values(frame);
}

static void
nucl_stack_clear(void)
{
  cl_object frame = nucl_stack_frame();
  cl_index size = nucl_frame_size(frame);
  while(size--) ecl_stack_frame_pop(frame);
}

/* ( lisp* -- list ) */
cl_object nucl_stack_to_list(void)
{
  cl_object frame = nucl_stack_frame();
  cl_object self = ECL_NIL;
  loop_across_frame_filo(elt, frame) {
    self = ecl_cons(elt, self);
  } end_loop_across_frame();
  nucl_stack_clear();
  return nucl_stack_push(self);
}

/* ( char* -- string ) */
cl_object nucl_stack_to_string(void)
{
  cl_object frame = nucl_stack_frame();
  cl_index size = nucl_frame_size(frame), idx=0;
  cl_object self = nucl_alloc_base_string(size);
  loop_across_frame_fifo(elt, frame) {
    self->base_string.self[idx++] = ECL_CHAR_CODE(elt);
  } end_loop_across_frame();
  nucl_stack_clear();
  return nucl_stack_push(self);
}

/* ( char* -- fixnum ) */
cl_object nucl_stack_to_fixnum(void)
{
  cl_object frame = nucl_stack_frame();
  cl_object self = ECL_NIL;
  intmax_t acc = 0;
  int dig;
  loop_across_frame_fifo(elt, frame) {
    acc *= 10;
    switch(ECL_CHAR_CODE(elt)) {
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
      acc += ECL_CHAR_CODE(elt) - '0';
      break;
    default:
      ecl_internal_error("Character is not a digit!");
    }
    if (acc>MOST_POSITIVE_FIXNUM)
      ecl_internal_error("Integer is too big!");
  } end_loop_across_frame();
  nucl_stack_clear();
  self = ecl_make_fixnum((cl_fixnum)acc);
  return nucl_stack_push(self);
}

/* ( char* -- fixnum ) */
cl_object nucl_stack_to_hexnum(void)
{
  cl_object frame = nucl_stack_frame();
  cl_object self = ECL_NIL;
  intmax_t acc = 0;
  int dig;
  loop_across_frame_fifo(elt, frame) {
    acc *= 16;
    switch(ECL_CHAR_CODE(elt)) {
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
      acc += ECL_CHAR_CODE(elt) - '0';
      break;
    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f':
      acc += 10 + (ECL_CHAR_CODE(elt) - 'a');
      break;
    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
      acc += 10 + (ECL_CHAR_CODE(elt) - 'A');
      break;
    default:
      ecl_internal_error("Character is not a digit!");
    }
    if (acc>MOST_POSITIVE_FIXNUM)
      ecl_internal_error("Integer is too big!");
  } end_loop_across_frame();
  nucl_stack_clear();
  self = ecl_make_fixnum((cl_fixnum)acc);
  return nucl_stack_push(self);
}



/* -- Lali-ho I/O starts here ----------------------------------------------- */

cl_object ecl_make_nucl_stream(FILE *f);
DEFINE_SPECIAL(nucl_ostrm, "*ISTRM*", ECL_NIL); /* standard input */
DEFINE_SPECIAL(nucl_istrm, "*OSTRM*", ECL_NIL); /* standard output */

void
init_nucl_io(void)
{
  const cl_env_ptr the_env = ecl_process_env();
  cl_object ostrm = ecl_make_nucl_stream(stdout);
  cl_object istrm = ecl_make_nucl_stream(stdin);
  ECL_SETQ(the_env, nucl_ostrm, ostrm);
  ECL_SETQ(the_env, nucl_istrm, istrm);
}

#define ECL_EOF ECL_DUMMY_TAG

cl_object
nucl_stdout(void)
{
  const cl_env_ptr the_env = ecl_process_env();
  return ECL_SYM_VAL(the_env, nucl_ostrm);
}


cl_object
nucl_stdin(void)
{
  const cl_env_ptr the_env = ecl_process_env();
  return ECL_SYM_VAL(the_env, nucl_istrm);
}

cl_object
nucl_write_cstr(cl_object strm, const char *s)
{
  while(*s != '\0')
    si_write_char(strm, ECL_CODE_CHAR(*s++));
}

/* Ad-hoc printer */
void
nucl_write_string(cl_object strm, cl_object s)
{
  int aux;
  for(aux=0; aux<s->string.fillp; aux++)
    (s->d.t == t_string)
      ? si_write_char(strm, ECL_CODE_CHAR(s->string.self[aux]))
      : si_write_char(strm, ECL_CODE_CHAR(s->base_string.self[aux]));
}

void
nucl_write_fixnum(cl_object strm, cl_object s)
{
  cl_object frame = open_nucl_frame();
  cl_object c=ECL_NIL;
  cl_fixnum value = ecl_fixnum(s), dig;
  if(value<0) value = -value;
  do {
    dig = value%10;
    nucl_stack_push(ECL_CODE_CHAR(dig+'0'));
    value /= 10;
  } while(value!=0);
  if(ecl_fixnum(s) < 0)
    nucl_stack_push(ECL_CODE_CHAR('-'));
  loop_across_frame_filo(elt, frame) {
    si_write_char(strm, elt);
  } end_loop_across_frame();
  close_nucl_frame();
}

cl_object
nucl_write_object(cl_object strm, cl_object self)
{
  cl_type t = ecl_t_of(self);
  cl_object reg = ECL_NIL;
  int aux = 0;
  switch (t) {
  case t_character:
    nucl_write_cstr(strm, "#\\");
    if(ECL_CHAR_CODE(self) == '\n')
      nucl_write_cstr(strm, "Newline");
    else
      si_write_char(strm, self);
    break;
  case t_fixnum:
    nucl_write_fixnum(strm, self);
    break;
  case t_base_string:
  case t_string:
    nucl_write_cstr(strm, "\"");
    nucl_write_string(strm, self);
    nucl_write_cstr(strm, "\"");
    break;
  case t_symbol:                /* ignores packages, introduce t_token? */
    reg = self->symbol.name;
    nucl_write_string(strm, reg);
    break;
  case t_vector:
    nucl_write_cstr(strm, "[");
    loop_across_stack_fifo(elt, self) {
      nucl_write_object(strm, elt);
      if(++aux < self->vector.fillp)
        nucl_write_cstr(strm, " ");
    } end_loop_across_stack();
    nucl_write_cstr(strm, "]");
    break;
  case t_list:
    nucl_write_cstr(strm, "(");
    loop_for_on_unsafe(self) {
      reg = ECL_CONS_CAR(self);
      nucl_write_object(strm, reg);
      reg = ECL_CONS_CDR(self);
      if (ECL_CONSP(reg)) {
        nucl_write_cstr(strm, " ");
      } else if (!Null(reg)) {
        nucl_write_cstr(strm, " . ");
        nucl_write_object(strm, reg);
      }
    } end_loop_for_on_unsafe(self);
    nucl_write_cstr(strm, ")");
    break;
  default:
    {
      const char *name = ecl_type_info[t].name;
      nucl_write_cstr(strm, "#<");
      nucl_write_cstr(strm, name);
      nucl_write_cstr(strm, ">");
      return ECL_NIL;
    }
  }
}

/* Ad-hoc reader */
void
nucl_read_until(cl_object strm, cl_fixnum delim)
{
  cl_object frame = nucl_stack_frame();
  cl_object ch = ECL_NIL;
  while (!Null(ch = si_read_char(strm, ECL_NIL))) {
    nucl_stack_push(ch);
    if(ECL_CHAR_CODE(ch) == delim) break;
  }
}

cl_object
nucl_read_line(cl_object strm)
{
  nucl_read_until(strm, '\n');
  return nucl_stack_to_string();
}

static cl_object rtable = ECL_NIL;
static cl_object nucl_accept(cl_object strm, cl_object delim);

void
nucl_readtable_set(cl_object self, cl_fixnum c, enum ecl_chattrib cat,
                   cl_object macro)
{
  if (c >= RTABSIZE) {
    ecl_internal_error("Character is too big!");
  }
  self->readtable.table[c].dispatch = macro;
  self->readtable.table[c].syntax_type = cat;
}

struct ecl_readtable_entry *
nucl_readtable_get(cl_object self, cl_fixnum ch)
{
  if (ch >= RTABSIZE) {
    ecl_internal_error("Character is too big!");
  }
  return self->readtable.table+ch;
}

static void
default_reader(int narg, cl_object strm, cl_object ch)
{
  /* This reader reads either a token (symbol) or a number (fixnum). Common Lisp
     concerns itself with read-base, but we are going to ditch it in favor of a
     simpler interpretation -- digit first means a fixnum, otherwise a symbol.
     If the first digit is 0, then it must be a hexadecimal number, i.e 0xff. */
  struct ecl_readtable_entry *entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
  nucl_stack_push(ch);
  while (!Null(ch = si_read_char(strm, ECL_NIL))) {
    entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
    switch (entry->syntax_type) {
    case cat_constituent:
      nucl_stack_push(ch);
      break;
    case cat_terminating:
      si_unread_char(strm, ch);
      return;
    case cat_whitespace:
      si_unread_char(strm, ch);
      return;
    default:
      ecl_internal_error("Expecting too much, aren't we?");
    }
  }
}

static cl_object
limited_reader(cl_object strm, cl_object delim)
{
  cl_object object;
  do {
    object = nucl_accept(strm, delim);
    if(object == ECL_EOF || ecl_eql(object, delim))
      return object;
    else
      nucl_stack_push(object);
  } while(1);
  return ECL_NIL;
}

static cl_object
lparen_reader(int narg, cl_object strm, cl_object c)
{
  limited_reader(strm, ECL_CODE_CHAR(')'));
  return nucl_stack_to_list();
}

static cl_object
rparen_reader(int narg, cl_object strm, cl_object c)
{
  ecl_internal_error("rparen reader");
}

static cl_object
symbol_reader(int narg, cl_object strm, cl_object c)
{
  cl_object string, symbol;
  default_reader(2, strm, c);
  nucl_stack_to_string();
  string = nucl_stack_pop();
  symbol = nucl_alloc_symbol(string, OBJNULL);
  return nucl_stack_push(symbol);
}

static cl_object
string_reader(int narg, cl_object strm, cl_object c)
{
  nucl_read_until(strm, ECL_CHAR_CODE(c));
  nucl_stack_pop();             /* remove delimiter */
  return nucl_stack_to_string();
}

static cl_object
fixnum_reader(int narg, cl_object strm, cl_object c)
{
  default_reader(2, strm, c);
  return nucl_stack_to_fixnum();
}

static cl_object
hexnum_reader(int narg, cl_object strm, cl_object c)
{
  cl_object ch = si_read_char(strm, ECL_NIL);
  if (Null(ch)) {
    return ecl_make_fixnum(0);
  } else if (ECL_CHAR_CODE(ch) != 'x' && ECL_CHAR_CODE(ch) != 'X')  {
    si_unread_char(strm, ch);
    return ecl_make_fixnum(0);
  } else {
    default_reader(2, strm, c);
    return nucl_stack_to_hexnum();
  }
}

ecl_def_function(_lparen_reader, lparen_reader, static, const);
ecl_def_function(_rparen_reader, rparen_reader, static, const);
ecl_def_function(_symbol_reader, symbol_reader, static, const);
ecl_def_function(_string_reader, string_reader, static, const);
ecl_def_function(_fixnum_reader, fixnum_reader, static, const);
ecl_def_function(_hexnum_reader, hexnum_reader, static, const);

/* Super extra super sauce -- depending on the character next character we
   either parse a symbol, a fixnum or a hexnum, where the first character in the
   case of numbers specifies the sign. */
static cl_object
mixnum_reader(int narg, cl_object strm, cl_object c)
{
  cl_object reg = si_read_char(strm, ECL_NIL);
  struct ecl_readtable_entry *entry
    = nucl_readtable_get(rtable, ECL_CHAR_CODE(reg));
  if(entry->dispatch == _fixnum_reader || entry->dispatch == _hexnum_reader) {
    reg = _ecl_funcall3(entry->dispatch, strm, reg);
    return ecl_eql(c, ECL_CODE_CHAR('-'))
      ? ecl_make_fixnum(-ecl_fixnum(reg))
      : reg;
  }
  return symbol_reader(2, strm, c);
}
ecl_def_function(_mixnum_reader, mixnum_reader, static, const);

void
init_nucl_reader(void)
{
  rtable = nucl_alloc_readtable(); /* FIXME initializes global var */
  struct ecl_readtable_entry *rtab = rtable->readtable.table;

  for (int i = 0;  i < RTABSIZE;  i++) {
    rtab[i].syntax_type = cat_constituent;
    rtab[i].dispatch = _symbol_reader;
  }

  for (char *s="123456789"; *s!='\0'; s++)
    rtab[*s].dispatch = _fixnum_reader;

  rtab['0'].dispatch = _hexnum_reader;
  rtab['-'].dispatch = _mixnum_reader;
  rtab['+'].dispatch = _mixnum_reader;

  nucl_readtable_set(rtable, '\t', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, '\n', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, '\f', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, '\r', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, ' ', cat_whitespace,  ECL_NIL);

  nucl_readtable_set(rtable, '"', cat_terminating, _string_reader);
  nucl_readtable_set(rtable, '(', cat_terminating, _lparen_reader);
  nucl_readtable_set(rtable, ')', cat_terminating, _rparen_reader);
}

static cl_object
skip_whitespace(cl_object strm, cl_object delim)
{
  struct ecl_readtable_entry *entry = NULL;
  cl_object ch = ECL_NIL;
  do {
    ch = si_read_char(strm, ECL_EOF);
    if (ch == ECL_EOF || ecl_eql(ch, delim)) return ch;
    entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
    if (entry->syntax_type != cat_whitespace) {
      return ch;
    }
  } while(1);
}

static cl_object
nucl_accept(cl_object strm, cl_object delim)
{
  cl_object frame = open_nucl_frame();
  struct ecl_readtable_entry *entry = NULL;
  cl_object ch = ECL_NIL;
  cl_object result = ECL_NIL;
  ch = skip_whitespace(strm, delim);
  if (ch == ECL_EOF || ecl_eql(delim, ch)) {
    close_nucl_frame();
    return ch;
  }
  entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
  switch (entry->syntax_type) {
  case cat_constituent:
    /* Here's some nuance -- if the first constituent character has an
       associated dispatch function, then we use it instead of a default
       reader. In our case this always happens. */
    if(Null(entry->dispatch))
      default_reader(2, strm, ch);
    else
      result = _ecl_funcall3(entry->dispatch, strm, ch);
    break;
  case cat_terminating:
    result = _ecl_funcall3(entry->dispatch, strm, ch);
    break;
  default:
    ecl_internal_error("Expecting too much, aren't we?");
  }
  close_nucl_frame();
  return result;
}


/* -- F42 starts here ------------------------------------------------------- */

DEFINE_SPECIAL(nucl_dt, "*DT*", ECL_NIL);  /* dictionary */
DEFINE_SPECIAL(nucl_cmpp, "*CMPP*", ECL_NIL); /* compilep */

static void
init_nucl_dictionary(void)
{
  const cl_env_ptr the_env = ecl_process_env();
  cl_object dict = ecl_make_stack(0);
  ECL_SETQ(the_env, nucl_dt, dict);
}

static void
free_nucl_dictionary(void)
{
  const cl_env_ptr the_env = ecl_process_env();
  cl_object dict = ECL_SYM_VAL(the_env, nucl_dt);
  ecl_free_stack(dict);
  ECL_SETQ(the_env, nucl_dt, ECL_NIL);
}


static bool
nucl_strcmp(cl_object x, cl_object y)
{
  /* only base strings */
  cl_index
    fp1 = x->base_string.fillp,
    fp2 = y->base_string.fillp;
  if(fp1==fp2)
    return memcmp(x->base_string.self, y->base_string.self, fp1);
  else
    return 1;
}

static bool
nucl_cstrcmp(cl_object x, const char *s, cl_index fp2)
{
  /* only base strings */
  cl_index fp1 = x->base_string.fillp;
  if(fp1==fp2)
    return memcmp(x->base_string.self, s, fp1);
  else
    return 1;
}

static cl_object
nucl_search_dictionary(cl_object name)
{
  /* We iterate from the last element to allow shadowing if we decide on it. */
  const cl_env_ptr the_env = ecl_process_env();
  cl_object dict = ECL_SYM_VAL(the_env, nucl_dt);
  loop_across_stack_fifo(symbol, dict) {
    cl_object s_name = symbol->symbol.name;
    if (nucl_strcmp(name, s_name) == 0)
      return symbol;
  } end_loop_across_stack();
  return ECL_UNBOUND;
}

static cl_object
nucl_append_dictionary(cl_object symbol, cl_object value)
{
  cl_env_ptr the_env = ecl_core.first_env;
  cl_object dict = ECL_SYM_VAL(the_env, nucl_dt);
  ECL_SET(symbol, value);
  ecl_stack_push(dict, symbol);
  return symbol;
}

cl_object nucl_word_def(int narg, cl_object op) {
  cl_env_ptr the_env = ecl_core.first_env;
  cl_object cmpp = ECL_SYM_VAL(the_env, nucl_cmpp);
  cl_object strm = nucl_stdout();
  if(Null(cmpp)) {
    ECL_SETQ(the_env, nucl_cmpp, ECL_T);
    return ECL_NIL;
  }
  if (!nucl_cstrcmp(op->symbol.name, ";", 1)) {
    ECL_SETQ(the_env, nucl_cmpp, ECL_NIL);
    if (cmpp == ECL_T)
      nucl_write_cstr(strm, "$$$ error: empty definition");
    else {
      nucl_append_dictionary(cmpp, nucl_stack_to_list());
      nucl_stack_pop();
    }
  } else if (!nucl_cstrcmp(op->symbol.name, ":", 1)) {
    nucl_write_cstr(strm, "$$$ error: nested compilation");
  } else if (cmpp == ECL_T) {
    ECL_SETQ(the_env, nucl_cmpp, op);
  } else {
    cl_object word = nucl_search_dictionary(op->symbol.name);
    (word == ECL_UNBOUND)
      ? nucl_write_cstr(strm, "$$$ error: undefined word")
      : nucl_stack_push(word);
  }
  return ECL_NIL;
}

cl_object nucl_word_fed(int narg, cl_object op) {
  cl_object strm = nucl_stdout();
  nucl_write_cstr(strm, "$$$ error: not compiling");
  return ECL_NIL;
}

cl_object nucl_eval_word(int narg, cl_object word) {
  cl_object value = word->symbol.value;
  cl_object strm = nucl_stdout();
  switch(ecl_t_of(value)) {
  case t_list:
    loop_for_on_unsafe(value) {
      cl_object word = ECL_CONS_CAR(value);
      if(ecl_t_of(word) == t_symbol) {
        nucl_eval_word(1, word);
      } else {
        nucl_stack_push(word);
      }
    } end_loop_for_on_unsafe (command);
    break;
  default:
    _ecl_funcall2(value, word);
  }
  return ECL_NIL;
}

cl_object nucl_call_word(int narg, cl_object op) {
  cl_env_ptr the_env = ecl_core.first_env;
  cl_object strm = nucl_stdout();
  cl_object cmpp = ECL_SYM_VAL(the_env, nucl_cmpp);
  if(Null(cmpp)) {
    cl_object word = nucl_search_dictionary(op->symbol.name);
    cl_object strm = nucl_stdout();
    (word == ECL_UNBOUND)
      ? nucl_write_cstr(strm, ">>> error: undefined word")
      : nucl_eval_word(1, word);
  } else {
    nucl_word_def(1, op);
  }
  return op;
}

ecl_def_function(_nucl_word_def, nucl_word_def, static, const);
ecl_def_function(_nucl_word_fed, nucl_word_fed, static, const);

cl_object nucl_word_ps(int narg, cl_object op) {
  cl_object strm = nucl_stdout();
  cl_object frame = nucl_stack_frame();
  cl_index ssize = nucl_stack_size();
  cl_object size = ecl_make_fixnum(ssize);
  nucl_write_cstr(strm, "[");
  nucl_write_object(strm, size);
  nucl_write_cstr(strm, "] ");
  loop_across_frame_fifo(elt, frame) {
    nucl_write_object(strm, elt);
    nucl_write_cstr(strm, " ");
  } end_loop_across_frame();
  return size;
}

cl_object nucl_word_pd(int narg, cl_object op) {
  cl_env_ptr the_env = ecl_core.first_env;
  cl_object dict = ECL_SYM_VAL(the_env, nucl_dt);
  cl_object strm = nucl_stdout();
  loop_across_stack_fifo(elt, dict) {
    nucl_write_object(strm, elt);
    nucl_write_cstr(strm, " ");
  } end_loop_across_stack();
  return ECL_NIL;
}

cl_object nucl_word_dp(int narg, cl_object op) {
  cl_object strm = nucl_stdout();
  cl_index ssize = nucl_stack_size();
  /* cl_object size = ecl_make_fixnum(ssize); */
  /* nucl_write_cstr(strm, "["); */
  /* nucl_write_object(strm, size); */
  /* nucl_write_cstr(strm, "] "); */
  if(ssize == 0) {
    nucl_write_cstr(strm, "error: stack underflow");
    return ECL_NIL;
  } else {
    cl_object elt = nucl_stack_pop();
    nucl_write_object(strm, elt);
    nucl_write_cstr(strm, " ");
    return elt;
  }
}

ecl_def_function(_nucl_word_ps, nucl_word_ps, static, const);
ecl_def_function(_nucl_word_pd, nucl_word_pd, static, const);
ecl_def_function(_nucl_word_dp, nucl_word_dp, static, const);

/* Our dictionary is based on symbols. Each symbol in a dictionary has a name
   and a value. We may need to rethink it at some point.  */

#define make_dict_entry(name,value) \
  ecl_cast_ptr(cl_object, &ecl_constexpr_symbol(ecl_stp_special, name, value))

static cl_object nucl_dictionary_default_entries[] = {
  make_dict_entry(":", _nucl_word_def),
  make_dict_entry(";", _nucl_word_fed),

  make_dict_entry(".", _nucl_word_dp),
  make_dict_entry(".S", _nucl_word_ps),
  make_dict_entry(".D", _nucl_word_pd),
  NULL,
};

void init_nucl_dictionary_entries()
{
  const cl_env_ptr the_env = ecl_process_env();
  cl_object dict = ECL_SYM_VAL(the_env, nucl_dt);
  cl_object *iterator = nucl_dictionary_default_entries;
  for(; *iterator != NULL; iterator++) {
    ecl_stack_push(dict, *iterator);
  }
}

cl_object nucl_read_command (cl_object istrm)
{
  cl_object result = limited_reader(istrm, ECL_CODE_CHAR('\n'));
  nucl_stack_to_list();
  return result;
}

cl_object nucl_execute_command (cl_object command)
{
  loop_for_on_unsafe(command) {
    cl_object word = ECL_CONS_CAR(command);
    if(ecl_t_of(word) == t_symbol) {
      nucl_call_word(0, word);
    } else {
      nucl_stack_push(word);
    }
  } end_loop_for_on_unsafe (command);
  return ECL_NIL;
}

void nucl_repl (void)
{
  const cl_env_ptr the_env = ecl_process_env();
  cl_object result, command, ostrm, istrm;
  cl_index idx;
  init_nucl_io();
  init_nucl_reader();
  init_nucl_dictionary();
  init_nucl_dictionary_entries();

  ostrm = nucl_stdout();
  istrm = nucl_stdin();

  cl_object frame = open_nucl_frame(); /* top level frame */
  do {
    if(Null(ECL_SYM_VAL(the_env, nucl_cmpp)))
      nucl_write_cstr(ostrm, "nucl> ");
    else
      nucl_write_cstr(ostrm, "... ");
    result = nucl_read_command(istrm);
    command = nucl_stack_pop();
    nucl_execute_command(command);
    if(Null(ECL_SYM_VAL(the_env, nucl_cmpp)))
      nucl_write_cstr(ostrm, "... ok\n");
  } while(result != ECL_EOF);
  close_nucl_frame();
  nucl_write_cstr(ostrm, "... bye\n");
}


/* -- Entry point ----------------------------------------------------------- */

int main() {
  cl_env_ptr the_env = ecl_core.first_env;
  ecl_boot();
  ecl_add_module(ecl_module_process);
  ecl_add_module(ecl_module_stacks);

  printf("Hello ECL! %p\n", the_env);
  nucl_repl();
  printf("Good bye ECL! %p\n", the_env);

  ecl_halt();
  return 0;
}
