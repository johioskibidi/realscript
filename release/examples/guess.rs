# Guess the number (run this in a normal terminal, it asks you questions)

secret = random(1, 100)
tries = 0

say "I picked a secret number from 1 to 100."

repeat forever
  answer = ask("Your guess?")
  guess = number(answer)
  tries = tries + 1
  if guess < secret
    say "Too small!"
  else if guess > secret
    say "Too big!"
  else
    say "Yes! You got it in " + tries + " tries."
    stop
  end
end
