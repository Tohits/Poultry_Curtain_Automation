const jwt = require('jsonwebtoken');
require('dotenv').config();

const JWT_SECRET = process.env.JWT_SECRET;

if (!JWT_SECRET) {
    console.error('\nERROR: JWT_SECRET is not set in 02_Backend_Render/.env file!');
    console.error('Usage: Create .env file with JWT_SECRET=your_secret or run:');
    console.error('  $env:JWT_SECRET="your_secret_from_render"; node generate-token.js\n');
    process.exit(1);
}

const token = jwt.sign(
    { role: 'device', deviceId: 'POULTRY_001' },
    JWT_SECRET,
    { expiresIn: '3650d' } // 10 years validity
);

console.log('\n================================================================');
console.log('SUCCESS! YOUR DEVICE JWT TOKEN FOR POULTRY_001:');
console.log('================================================================');
console.log(token);
console.log('================================================================\n');
