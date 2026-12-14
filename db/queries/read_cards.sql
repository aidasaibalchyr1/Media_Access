SELECT level, type_id, place_id, status_id, encode(number_tag, 'hex'), number_cipher, name_cipher, type_tag, type_cipher, place_tag, place_cipher, date_cipher, status_tag, status_cipher
FROM card_details
WHERE snapshot = $1 AND level <= $2
AND ($3 = '' OR number_tag = decode($3,'hex'))
AND ($4 = '' OR type_tag = $4)
ORDER BY id;
