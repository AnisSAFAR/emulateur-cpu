.DATA
x DW 42
arr DB 20,21,22
y DB 10
.CODE
start: MOV AX,[x]
loop: ADD AX,[y]
JMP loop
MOV [x],AX