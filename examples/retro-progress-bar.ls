for i = 1 to 10
  type "["
  for j = 1 to i
    type "#"
  endfor
  for k = i to 9
    type "-"
  endfor
  type "]"
  key ENTER
  wait 300
endfor
type "Done!"
key ENTER
