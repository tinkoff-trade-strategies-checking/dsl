param rsi_period = 14
param oversold = 30 range 10..40 step 5
param overbought = 70 range 60..90 step 5
param size_pct = 100

rule "покупка на перепроданности"
  when position == 0 and rsi(close, rsi_period) < oversold
  then buy size_pct % cash
  because "RSI({rsi_period}) ниже {oversold}: {rsi(close, rsi_period)}"

rule "продажа на перекупленности"
  when position > 0 and rsi(close, rsi_period) > overbought
  then sell all
  because "RSI({rsi_period}) выше {overbought}: {rsi(close, rsi_period)}"
