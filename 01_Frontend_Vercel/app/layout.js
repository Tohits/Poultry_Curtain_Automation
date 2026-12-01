import React from 'react';

export const metadata = {
  title: 'Poultry Farm Curtain Automation',
  description: 'Smart IoT Winch Motor & Curtain Control System',
};

export default function RootLayout({ children }) {
  return (
    <html lang="en">
      <head>
        <script src="https://cdn.tailwindcss.com"></script>
      </head>
      <body className="bg-slate-900 text-slate-100 min-h-screen font-sans antialiased">
        {children}
      </body>
    </html>
  );
}
