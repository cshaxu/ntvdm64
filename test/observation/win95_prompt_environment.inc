push cs
push word .prompt_command-code
push word 1
api 1,166
cmp ax,32
jb .prompt_done
.prompt_wait:
api 1,29
push cs
push word .prompt_output-code
push word 0
api 1,85
cmp ax,-1
je .prompt_wait
push ax
api 1,81
.prompt_done:
jmp .prompt_after
.prompt_command db 'O:\tmp\p95\PATCH\PROMPT.COM',0
.prompt_output db 'O:\tmp\p95\PATCH\PROMPT.BIN',0
.prompt_after:
