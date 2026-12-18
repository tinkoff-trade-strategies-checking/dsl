param level = 2

rule "r"
  when close > open
  then buy 10 lots limit close
  because "ok"
