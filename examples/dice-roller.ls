let x = 1
for i = 1 to 5
  wait 200
endfor
let x = (millis % 6) + 1
type "Rolled: "
print x
key ENTER
