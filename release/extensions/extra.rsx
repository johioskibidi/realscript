# RealScript extension: extra
# Every 'command' here works in any .rs file that runs from this folder
# or from any folder below it.

extension "extra"

command shout(words)
  say upper(words) + "!"
end

command stars(n)
  line = ""
  repeat n times
    line = line + "*"
  end
  return line
end

command greet(name)
  return "Hello, " + name + "!"
end
