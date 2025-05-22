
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
nucl_write(const char *s, cl_object strm)
{
  while(*s != '\0')
    si_write_char(strm, ECL_CODE_CHAR(*s++));
}

cl_object
nucl_print(cl_object self, cl_object strm)
{
  cl_type t = ecl_t_of(self);
  switch (t) {
  case t_base_string:
    nucl_write(self->base_string.self, strm);
    break;
  default:
    {
      const char *name = ecl_type_info[t].name;
      nucl_write("#<", strm);
      nucl_write(name, strm);
      nucl_write(">", strm);
      return ECL_NIL;
    }
  }
}

cl_object
nucl_readl(cl_object self, cl_object strm)
{
  cl_object stack = ecl_make_stack(0), c=ECL_NIL;
  cl_index idx, size;
  while (!Null(c = si_read_char(strm, ECL_NIL))) {
    ecl_stack_push(stack, c);
    if(ECL_CHAR_CODE(c) == '\n') break;
  }
  size = stack->vector.fillp;
  if(Null(self)) {
    self = nucl_alloc_base_string(size);
  } else {
    self->base_string.self[size] = '\0';
  }
  for(idx=0; idx<size; idx++)
    self->base_string.self[idx] = ECL_CHAR_CODE(stack->vector.self.t[idx]);
  return self;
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
  nucl_write(string, ostrm);
  line = nucl_readl(ECL_NIL, istrm);
  nucl_print(line, ostrm);
  ecl_dealloc(line);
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

  printf("\n[:stream t] --------------------------------\n");
  smoke_stream();
  printf("-----------------------------------------------\n\n");


  printf("Good bye ECL! %p\n", the_env);

  ecl_halt();
  return 0;
}
