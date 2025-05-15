
/* -- imports ------------------------------------------------------- */

#include <ecl/ecl.h>
#include <ecl/ecl-inl.h>
#include <ecl/internal.h>
#include <ecl/external.h>

/* Test code */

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

ecl_def_function(_nucl_flamethrower, nucl_flamethrower, static, const);
ecl_def_function(_nucl_extinguisher, nucl_extinguisher, static, const);

int main() {
  cl_env_ptr the_env = ecl_core.first_env;
  ecl_boot();
  ecl_add_module(ecl_module_process);
  ecl_add_module(ecl_module_stacks);

  printf("Hello ECL! %p\n", the_env);

  printf("\n\n[:handler t :restart t] -----------------------\n");
  ECL_CATCH_BEGIN(the_env, ecl_ct_resume_tag); {
    ecl_call_with_handler(_nucl_extinguisher, _nucl_flamethrower);
  } ECL_CATCH_END;
  printf("-----------------------------------------------\n");

  printf("\n\n[:handler t :restart nil] ---------------------\n");
  ecl_call_with_handler(_nucl_extinguisher, _nucl_flamethrower);
  printf("-----------------------------------------------\n");

  printf("\n\n[:handler nil] --------------------------------\n");
  nucl_flamethrower(0);
  printf("-----------------------------------------------\n");

  printf("\n\nGood bye ECL! %p\n", the_env);
  ecl_halt();
  return 0;
}
