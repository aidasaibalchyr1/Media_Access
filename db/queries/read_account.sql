SELECT id, encode(salt, 'hex'), encode(verifier, 'hex'), encode(payload, 'hex'), (login_tag IS NULL)
FROM accounts
WHERE login_tag = decode($1, 'hex') OR login_tag IS NULL
ORDER BY (login_tag IS NULL)
LIMIT 1;
