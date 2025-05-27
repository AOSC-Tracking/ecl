
/* -- imports ------------------------------------------------------- */

#include <ecl/ecl.h>
#include <ecl/ecl-inl.h>
#include <ecl/internal.h>
#include <ecl/external.h>
#include <ecl/bytecodes.h>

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

cl_object ecl_make_nucl_stream(FILE *f);

/* -- Lali-ho I/O starts here ----------------------------------------------- */
cl_object
nucl_alloc_base_string(cl_index s)
{
  int i;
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
nucl_stack_to_string(cl_object stack)
{
  cl_index size = stack->vector.fillp, idx;
  cl_object self = nucl_alloc_base_string(size);
  for(idx=0; idx<size; idx++)
    self->base_string.self[idx] = ECL_CHAR_CODE(stack->vector.self.t[idx]);
  return self;
}

cl_object
nucl_stack_to_list(cl_object stack)
{
  cl_index size = stack->vector.fillp, idx;
  cl_object self = ECL_NIL;
  loop_across_stack_filo(elt, stack) {
    self = ecl_cons(elt, self);
  } end_loop_across_stack();
  return self;
}

cl_object
nucl_stack_to_fixnum(cl_object stack)
{
  cl_index size = stack->vector.fillp, idx;
  cl_object self = ECL_NIL;
  intmax_t acc = 0;
  int dig;
  loop_across_stack_fifo(elt, stack) {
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
  } end_loop_across_stack();
  return ecl_make_fixnum((cl_fixnum)acc);
}

cl_object
nucl_stack_to_hexnum(cl_object stack)
{
  cl_index size = stack->vector.fillp, idx;
  cl_object self = ECL_NIL;
  intmax_t acc = 0;
  int dig;
  loop_across_stack_fifo(elt, stack) {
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
  } end_loop_across_stack();
  return ecl_make_fixnum((cl_fixnum)acc);
}

cl_object
nucl_write_cstr(cl_object strm, const char *s)
{
  while(*s != '\0')
    si_write_char(strm, ECL_CODE_CHAR(*s++));
}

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
  cl_object stack = ecl_make_stack(0), c=ECL_NIL;
  cl_fixnum value = ecl_fixnum(s), dig;
  if(value<0) value = -value;
  do {
    dig = value%10;
    ecl_stack_push(stack, ECL_CODE_CHAR(dig+'0'));
    value /= 10;
  } while(value!=0);
  if(ecl_fixnum(s) < 0)
    ecl_stack_push(stack, ECL_CODE_CHAR('-'));
  loop_across_stack_filo(elt, stack) {
    si_write_char(strm, elt);
  } end_loop_across_stack();
}

cl_object
nucl_read_until(cl_object strm, cl_fixnum delim)
{
  cl_object stack = ecl_make_stack(0), c=ECL_NIL;
  while (!Null(c = si_read_char(strm, ECL_NIL))) {
    ecl_stack_push(stack, c);
    if(ECL_CHAR_CODE(c) == delim) break;
  }
  return stack;
}

cl_object
nucl_read_line(cl_object strm)
{
  cl_object stack = nucl_read_until(strm, '\n');
  return nucl_stack_to_string(stack);
}

/* Ad-hoc printer */
cl_object
nucl_write_object(cl_object strm, cl_object self)
{
  cl_type t = ecl_t_of(self);
  cl_object reg = ECL_NIL;
  int aux = 0;
  switch (t) {
  case t_character:
    nucl_write_cstr(strm, "#\\");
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
    for(aux=0; aux<reg->string.fillp; aux++)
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

static cl_object
default_reader(int narg, cl_object strm, cl_object ch)
{
  /* This reader reads either a token (symbol) or a number (fixnum). Common Lisp
     concerns itself with read-base, but we are going to ditch it in favor of a
     simpler interpretation -- digit first means a fixnum, otherwise a symbol.
     If the first digit is 0, then it must be a hexadecimal number, i.e 0xff. */
  struct ecl_readtable_entry *entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
  cl_object stack = ecl_make_stack(0);
  ecl_stack_push(stack, ch);
  while (!Null(ch = si_read_char(strm, ECL_NIL))) {
    entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
    switch (entry->syntax_type) {
    case cat_constituent:
      ecl_stack_push(stack, ch);
      break;
    case cat_terminating:
      si_unread_char(strm, ch);
      return stack;
    case cat_whitespace:
      return stack;
    default:
      ecl_internal_error("Expecting too much, aren't we?");
    }
  }
  return stack;
}

static cl_object
comment_reader(int narg, cl_object strm, cl_object c)
{
  ecl_internal_error("comment reader");
}

static cl_object
lparen_reader(int narg, cl_object strm, cl_object c)
{
  cl_object stack = ecl_make_stack(0), object;
  cl_object delim = ECL_CODE_CHAR(')');
  do {
    object = nucl_accept(strm, delim);
    if(Null(object))
      ecl_internal_error("Unexpected end of file");
    else if(ecl_eql(object, delim))
      break;
    else
      ecl_stack_push(stack, object);
  } while(1);
  return nucl_stack_to_list(stack);
}

static cl_object
rparen_reader(int narg, cl_object strm, cl_object c)
{
  ecl_internal_error("rparen reader");
}

static cl_object
symbol_reader(int narg, cl_object strm, cl_object c)
{
  cl_object stack = default_reader(2, strm, c);
  cl_object string = nucl_stack_to_string(stack);
  return ecl_cons(ECL_CODE_CHAR('T'), string);
}

static cl_object
string_reader(int narg, cl_object strm, cl_object c)
{
  cl_object stack = nucl_read_until(strm, ECL_CHAR_CODE(c));
  ecl_stack_popu(stack);
  return nucl_stack_to_string(stack);
}

static cl_object
fixnum_reader(int narg, cl_object strm, cl_object c)
{
  cl_object stack = default_reader(2, strm, c);
  cl_object result = nucl_stack_to_fixnum(stack);
  return result;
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
    cl_object stack = default_reader(2, strm, c);
    cl_object result = nucl_stack_to_hexnum(stack);
    return result;
  }
}

/* ecl_def_function(_default_reader, default_reader, static, const); */
ecl_def_function(_comment_reader, comment_reader, static, const);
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
  rtable = ecl_alloc_object(t_readtable);
  struct ecl_readtable_entry *rtab = (struct ecl_readtable_entry *)
    ecl_alloc(RTABSIZE * sizeof(struct ecl_readtable_entry));
  rtable->readtable.locked = 0;
  rtable->readtable.read_case = ecl_case_preserve; /* enum ecl_readtable_case */
  rtable->readtable.table = rtab;
  for (int i = 0;  i < RTABSIZE;  i++) {
    rtab[i].syntax_type = cat_constituent; /* enum ecl_chattrib */
    rtab[i].dispatch = _symbol_reader;
  }
  for (char *s="123456789"; *s!='\0'; s++)
    rtab[*s].dispatch = _fixnum_reader;
  rtab['0'].dispatch = _hexnum_reader;
  rtab['-'].dispatch = _mixnum_reader;
  rtab['+'].dispatch = _mixnum_reader;
#ifdef ECL_UNICODE
  rtable->readtable.hash = ECL_NIL;
#endif

  nucl_readtable_set(rtable, '\t', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, '\n', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, '\f', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, '\r', cat_whitespace, ECL_NIL);
  nucl_readtable_set(rtable, ' ', cat_whitespace,  ECL_NIL);

  nucl_readtable_set(rtable, '"', cat_terminating, _string_reader);
  nucl_readtable_set(rtable, '(', cat_terminating, _lparen_reader);
  nucl_readtable_set(rtable, ')', cat_terminating, _rparen_reader);
  nucl_readtable_set(rtable, ';', cat_terminating, _comment_reader);
}

static cl_object
skip_whitespace(cl_object strm, cl_object delim)
{
  struct ecl_readtable_entry *entry = NULL;
  cl_object ch = ECL_NIL;
  do {
    ch = si_read_char(strm, delim);
    if (Null(ch) || ecl_eql(ch, delim)) return ch;
    entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
    if (entry->syntax_type != cat_whitespace) {
      return ch;
    }
  } while(1);
}

static cl_object
nucl_accept(cl_object strm, cl_object delim)
{
  struct ecl_readtable_entry *entry = NULL;
  cl_object stack = ecl_make_stack(0);
  cl_object ch = ECL_NIL;
  cl_object result = ECL_NIL;
  ch = skip_whitespace(strm, delim);
  if (Null(ch) || ecl_eql(delim, ch)) {
    return ch;
  }
  entry = nucl_readtable_get(rtable, ECL_CHAR_CODE(ch));
  switch (entry->syntax_type) {
  case cat_constituent:
    /* Here's some nuance -- if the first constituent character has an
       associated dispatch function, then we use it instead of a default
       reader. In our case this always happens. */
    result = Null(entry->dispatch)
      ? default_reader(2, strm, ch)
      : _ecl_funcall3(entry->dispatch, strm, ch);
    break;
  case cat_terminating:
    result = _ecl_funcall3(entry->dispatch, strm, ch);
    break;
  default:
    ecl_internal_error("Expecting too much, aren't we?");
  }
  return result;
}

/* -- Lali-ho I/O ends here ------------------------------------------------- */

void
smoke_stream (void)
{
  cl_object ostrm = ecl_make_nucl_stream(stdout);
  cl_object istrm = ecl_make_nucl_stream(stdin);
  cl_object line = ECL_NIL;
  char *string = "Hello World> ", c;
  int i;
  printf(">>> smoke_stream: stream is %p\n", ostrm);
  nucl_write_cstr(ostrm, string);
  line = nucl_read_line(istrm);
  nucl_write_object(ostrm, line);
  ecl_dealloc(line);
}

void
smoke_accept (void)
{
  cl_object ostrm = ecl_make_nucl_stream(stdout);
  cl_object istrm = ecl_make_nucl_stream(stdin);
  cl_object result = ECL_NIL;
  init_nucl_reader();
  printf(">>> smoke_accept: readtable is %p\n", rtable);
  nucl_write_cstr(ostrm, "token> ");
  result = nucl_accept(istrm, ECL_NIL);
  nucl_write_object(ostrm, result);
  printf("\n");
}

int main() {
  cl_env_ptr the_env = ecl_core.first_env;
  ecl_boot();
  ecl_add_module(ecl_module_process);
  ecl_add_module(ecl_module_stacks);

  printf("Hello ECL! %p\n", the_env);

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

  /* Just install the handler. */
  cl_object handlers = ecl_cons_stack(_nucl_extinguisher, ECL_NIL);
  ECL_SETQ(the_env, ECL_SIGNAL_HANDLERS, handlers);

  printf("\n[:bytecodes t] --------------------------------\n");
  smoke_bytecodes();
  printf("-----------------------------------------------\n\n");

  /* printf("\n[:stream t] --------------------------------\n"); */
  /* smoke_stream(); */
  /* printf("-----------------------------------------------\n\n"); */

  printf("\n[:accept t] --------------------------------\n");
  smoke_accept();
  printf("-----------------------------------------------\n\n");

  printf("Good bye ECL! %p\n", the_env);

  ecl_halt();
  return 0;
}
