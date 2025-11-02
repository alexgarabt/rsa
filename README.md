------------------
RSA key generation
------------------
(N) bits keys

* p,q € [2^(N-1),2^(N)] (primer numbers)

* n = pq -> [(n) represented by (2N) bits] (modulus)

* lambda(n) = [lcm(lambda(p), lambda(q)) = lcm(p-1, q-1)] (keep secret)
    * phi -> euler totient function
    * lamda -> Carmichael's totient function
    * p & q -> prime
    * lambda(p) = phi(p) = p - 1
    * lambda(q) = phi(q) = q - 1
    * lcm(a,b) = |ab|/gcd(a,b)

* choose (interger) -> [e € (1,lamda(n)) && gcd(e,lamda(n))==1] (public key)
    * (e) having (short bit-length) and (small hamming weight) -> (++ efficiente encryption
    * Most common (e) -> (2^16) + 1
    * Smallest (fastest) -> 3 (insecure)

# {e,n} -> public key

* [d <--> d = (e^-1) mod (lambda(n))] (private key)
    * modular inverse of (e) mod lambda(n)
    * Solve -> d*e = 1 mod lamda(n)
    * (using extender euclidean algorithm)

# {d,n} -> private key

------------------------
RSA encrytion decryption
------------------------
M -> Message

* M -> [integer (m) the padded plaintext -> m € [0, n)](padding scheme)

# Encryption with the public key {e,n}
* C = [(m^e) mod (n)] (encrypted message)

# Decryptino with the private key {d,n}
* compute [(C^d) = (m^e)^d = m mod n] (decrypted message)
    * recover M from m with the padding scheme
