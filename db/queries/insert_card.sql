INSERT INTO cards (number_tag, number_cipher, name_cipher, date_cipher, level, type_id, place_id, status_id)
VALUES (
    decode($1, 'hex'),
    decode($2, 'hex'),
    decode($3, 'hex'),
    decode($4, 'hex'),
    $5, $6, $7, $8
)
ON CONFLICT (number_tag) DO NOTHING
RETURNING id;
